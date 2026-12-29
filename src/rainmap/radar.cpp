#include "rainmap/radar.h"
#include "app/jsonfile.h"
#include "rainmap/worldmap.h"

#include <QBuffer>
#include <QImageReader>
#include <QJsonArray>
#include <QLockFile>
#include <QRegularExpression>
#include <QtMath>
#include <algorithm>
#include <cmath>

static qint64 newest(const QJsonObject &index) {
    return index["radar"].toObject()["past"].toArray().last()["time"].toInteger();
}

Radar::Radar() {
    m_network.setTransferTimeout(15000);
    m_network.setRedirectPolicy(QNetworkRequest::ManualRedirectPolicy);
    m_refresh.setInterval(60000);
    m_settle.setSingleShot(true);
    m_settle.setInterval(400); // Nothing is asked for while the map is still moving.
    m_step.setSingleShot(true);
    m_clock.start();
    connect(&m_refresh, &QTimer::timeout, this, &Radar::update);
    connect(&m_settle, &QTimer::timeout, this, [this] { update(); });
    connect(&m_step, &QTimer::timeout, this, &Radar::next);
}

void Radar::setup(const QString &settings, const QString &cache, const QString &testRoot) {
    m_dir = QFileInfo(cache).path() + "/radar/";
    m_settings = QFileInfo(settings).path() + "/radar.json";
    m_test = testRoot;
    m_enabled = readObject(m_settings)["enabled"].toBool();
}

void Radar::setEnabled(bool enabled) {
    if (m_enabled == enabled) return;
    m_enabled = enabled;
    writeObject(m_settings, {{"enabled", enabled}});
    if (!enabled) {
        stop();
        m_frames.clear();
        m_beyond.clear();
    } else if (m_viewing) {
        m_refresh.start();
        m_settle.start();
    }
    emit changed();
}

QList<Radar::Square> Radar::squares(double latitude, double longitude, double zoom, double width, double height) {
    const QPointF middle = WorldMap::flat(latitude, longitude);
    const double all = 256 * std::exp2(zoom);
    // Pictures 512 wide, shown between 0.7 and 1.4 times that; 7 is the closest there is.
    for (int z = qBound(1, qRound(zoom - 1), 7);; --z) {
        const int many = 1 << z;
        const double x = middle.x() * many, y = middle.y() * many, w = width / all * many / 2, h = height / all * many / 2;
        QList<Square> found;
        for (int b = qMax(0, qFloor(y - h)); b <= qMin(many - 1, qFloor(y + h)); ++b)
            for (int a = qFloor(x - w); a <= qFloor(x + w); ++a)
                if (const Square one{z, ((a % many) + many) % many, b}; !found.contains(one))
                    found << one;
        if (found.size() > 12 && z > 1)
            continue;
        const auto far = [&](const Square &s) {
            const double side = std::abs(s.x + 0.5 - (x - std::floor(x / many) * many));
            return std::hypot(qMin(side, many - side), s.y + 0.5 - y);
        };
        std::stable_sort(found.begin(), found.end(), [&](const Square &a, const Square &b) { return far(a) < far(b); });
        return found.first(qMin(found.size(), qsizetype(12)));
    }
}

void Radar::look(double latitude, double longitude, double zoom, double width, double height) {
    if (width < 1 || height < 1) return;
    const bool begun = !m_viewing;
    m_viewing = true;
    const auto now = squares(latitude, longitude, zoom, width, height);
    if (!begun && now == m_squares) return;
    m_squares = now;
    m_waiting.clear();
    if (!m_enabled) return;
    if (!m_refresh.isActive()) m_refresh.start();
    m_settle.start();
    show();
}

void Radar::wantPast(bool past) {
    if (m_past == past) return;
    m_past = past;
    if (m_viewing && m_enabled && !m_settle.isActive()) plan();
}

void Radar::leave() {
    m_viewing = false;
    m_past = false;
    stop();
}

void Radar::stop() {
    m_refresh.stop();
    m_settle.stop();
    m_step.stop();
    m_waiting.clear();
    const auto asking = std::exchange(m_asking, {});
    for (auto it = asking.begin(); it != asking.end(); ++it) it.key()->abort();
}

void Radar::forget() {
    stop();
    m_frames.clear();
    m_beyond.clear();
    m_squares.clear();
    m_viewing = false;
    for (const auto &info : QDir(m_dir).entryInfoList({"*.png"}, QDir::Files)) QFile::remove(info.filePath());
    emit changed();
}

// done says whether the answer was any good.
void Radar::get(const QUrl &url, const QString &file, const std::function<bool(QByteArray)> &done) {
    auto *reply = m_network.get(asAlmanac(url));
    m_asking.insert(reply, file);
    m_sent << m_clock.elapsed();
    limitAnswer(reply, 2000000);
    connect(reply, &QNetworkReply::finished, this, [this, reply, done] {
        reply->deleteLater();
        if (!m_asking.remove(reply)) return;
        const bool ok = done(reply->error() == QNetworkReply::NoError && reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt() == 200
            ? reply->readAll() : QByteArray());
        if (ok) m_retry.success();
        else {
            m_retry.failed(reply);
            m_failed = true;
            m_waiting.clear();
        }
        show();
        next();
    });
}

void Radar::update() {
    if (!m_enabled || !m_viewing || !m_retry.ready()) return;
    // The list is on its way; what is in view then is planned from it.
    if (std::any_of(m_asking.cbegin(), m_asking.cend(), [](const QString &file) { return file.isEmpty(); })) return;
    QDir().mkpath(m_dir);
    const auto file = m_dir + "index.json";
    QLockFile lock(file + ".lock");
    if (!lock.tryLock(100)) return;
    const auto saved = readObject(file);
    const auto now = QDateTime::currentSecsSinceEpoch();
    const auto old = saved["maps"].toObject();
    if (now - saved["asked"].toInteger() < 600) {
        // Left halfway, or another window has a newer list.
        if (m_index.isEmpty() || m_newest != newest(old)) load(old);
        else plan();
        return;
    }
    writeObject(file, {{"asked", now}, {"maps", old}});
    if (readObject(file)["asked"].toInteger() != now) return;
    const auto host = m_test.isEmpty() ? QString("https://api.rainviewer.com") : m_test;
    get(QUrl(host + "/public/weather-maps.json"), {}, [this, file, now, old](QByteArray body) {
        const auto maps = QJsonDocument::fromJson(body).object();
        if (!maps.isEmpty()) writeObject(file, {{"asked", now}, {"maps", maps}});
        load(maps.isEmpty() ? old : maps);
        return !maps.isEmpty();
    });
    emit changed();
}

void Radar::load(const QJsonObject &index) {
    const QUrl host(index["host"].toString());
    const auto past = index["radar"].toObject()["past"].toArray();
    m_index.clear();
    m_newest = newest(index);
    if (host.scheme() == "https" && host.authority() == "tilecache.rainviewer.com") {
        m_host = m_test.isEmpty() ? host.toString(QUrl::RemovePath) : m_test;
        static const QRegularExpression pathPattern("^/v2/radar/[a-zA-Z0-9_-]+$");
        // Seven pictures ten minutes apart: the last hour.
        for (qsizetype i = past.size() - 1; i >= 0 && m_index.size() < 7; --i) {
            const auto row = past.at(i).toObject();
            const Frame frame{row["time"].toInteger(), row["path"].toString()};
            if (pathPattern.match(frame.path).hasMatch() && frame.time > 0 && frame.time <= QDateTime::currentSecsSinceEpoch())
                m_index << frame;
        }
    }
    m_failed = m_index.isEmpty();
    // Rain is out of date in a day; where the radars stand changes seldom.
    for (const auto &info : QDir(m_dir).entryInfoList({"*.png"}, QDir::Files))
        if (info.lastModified().secsTo(QDateTime::currentDateTime()) > (info.fileName().startsWith("beyond-") ? 30 : 1) * 86400) QFile::remove(info.filePath());
    plan();
}

QString Radar::fileOf(const QString &path, const Square &s) const {
    return m_dir + QString("%1-%2-%3-%4.png").arg(path.isEmpty() ? QString("beyond") : path.section('/', -1)).arg(s.z).arg(s.x).arg(s.y);
}

// What is missing for the map in view: the newest rain, then where no radar reaches,
// then the hour before.
void Radar::plan() {
    m_waiting.clear();
    const auto coming = m_asking.values();
    // While the map still moves nothing more is asked for; this comes again when it rests.
    if (!m_index.isEmpty() && m_viewing && m_enabled && !m_settle.isActive()) {
        const auto add = [this, &coming](const QString &path) {
            for (const Square &s : std::as_const(m_squares)) {
                const auto file = fileOf(path, s);
                const auto where = QString("/512/%1/%2/%3").arg(s.z).arg(s.x).arg(s.y);
                if (!coming.contains(file) && !QFile::exists(file))
                    m_waiting << Want{QUrl(m_host + (path.isEmpty() ? "/v2/coverage/0" + where + "/0/0_0.png" : path + where + "/2/1_1.png")), file};
            }
        };
        add(m_index.first().path);
        add({});
        if (m_past)
            for (qsizetype i = 1; i < m_index.size(); ++i) add(m_index[i].path);
    }
    show();
    next();
}

void Radar::show() {
    const auto have = [this](const QString &path) {
        QVariantList tiles;
        for (const Square &s : std::as_const(m_squares))
            if (const auto file = fileOf(path, s); QFile::exists(file))
                tiles << QVariantMap{{"file", file}, {"z", s.z}, {"x", s.x}, {"y", s.y}};
        return tiles;
    };
    m_frames.clear();
    for (const Frame &frame : std::as_const(m_index)) {
        const auto tiles = have(frame.path);
        m_frames.prepend(QVariantMap{{"time", double(frame.time * 1000)}, {"whole", !tiles.isEmpty() && tiles.size() == m_squares.size()}, {"tiles", tiles}});
    }
    m_beyond = have({});
    emit changed();
}

void Radar::next() {
    if (m_waiting.isEmpty() || !m_retry.ready()) return;
    while (!m_sent.isEmpty() && m_clock.elapsed() - m_sent.first() > 60000) m_sent.removeFirst();
    while (!m_waiting.isEmpty() && m_asking.size() < 3) {
        if (m_sent.size() >= 90) {
            m_step.start(int(60100 - (m_clock.elapsed() - m_sent.first())));
            return;
        }
        const Want want = m_waiting.takeFirst();
        get(want.url, want.file, [this, file = want.file](QByteArray body) {
            QBuffer buffer(&body);
            buffer.open(QIODevice::ReadOnly);
            QImageReader image(&buffer, "png");
            QSaveFile out(file);
            if (image.size() != QSize(512, 512) || image.read().isNull() || !out.open(QIODevice::WriteOnly)
                || out.write(body) != body.size() || !out.commit())
                return false;
            m_failed = false;
            return true;
        });
    }
}
