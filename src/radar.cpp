#include "radar.h"
#include "jsonfile.h"
#include "requests.h"

#include <QImageReader>
#include <QBuffer>
#include <QJsonArray>
#include <QLockFile>
#include <QRegularExpression>
#include <QtMath>
#include <cmath>

static qint64 newest(const QJsonObject &index) {
    return index["radar"].toObject()["past"].toArray().last()["time"].toInteger();
}

Radar::Radar() {
    m_network.setTransferTimeout(15000);
    m_network.setRedirectPolicy(QNetworkRequest::ManualRedirectPolicy);
    m_refresh.setInterval(60000);
    m_step.setSingleShot(true);
    m_step.setInterval(250); // At most 24 squares, well under the 100 requests a minute allowed.
    connect(&m_refresh, &QTimer::timeout, this, &Radar::update);
    connect(&m_step, &QTimer::timeout, this, &Radar::next);
}

void Radar::setup(const QString &settings, const QString &cache, const QString &testRoot, const QVariantMap &place) {
    m_dir = QFileInfo(cache).path() + "/radar/";
    m_settings = QFileInfo(settings).path() + "/radar.json";
    m_test = testRoot;
    m_place = place;
    m_enabled = readObject(m_settings)["enabled"].toBool();
}

void Radar::setEnabled(bool enabled) {
    if (m_enabled == enabled) return;
    m_enabled = enabled;
    writeObject(m_settings, {{"enabled", enabled}});
    view(m_viewing);
    emit changed();
}

void Radar::setPlace(const QVariantMap &place) {
    m_place = place;
    m_frames.clear();
    m_complete = 0;
    view(m_viewing);
    emit changed();
}

void Radar::view(bool visible) {
    m_viewing = visible;
    m_refresh.stop();
    m_pending.clear();
    if (m_reply) {
        auto reply = m_reply.data();
        m_reply.clear();
        reply->abort();
    }
    if (visible && m_enabled && !m_place.isEmpty()) {
        m_refresh.start();
        update();
    }
}

// done says whether the answer was any good.
void Radar::get(const QUrl &url, const std::function<bool(QByteArray)> &done) {
    QNetworkRequest request(url);
    request.setRawHeader("User-Agent", "Weather client");
    auto reply = m_network.get(request);
    m_reply = reply;
    limitAnswer(reply, 1000000);
    connect(reply, &QNetworkReply::finished, this, [this, reply, done] {
        reply->deleteLater();
        if (reply != m_reply) return;
        m_reply.clear();
        const bool ok = done(reply->error() == QNetworkReply::NoError && reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt() == 200
            ? reply->readAll() : QByteArray());
        if (ok) m_retry.success();
        else m_retry.failed(reply);
    });
}

void Radar::update() {
    if (m_reply || !m_pending.isEmpty() || !m_retry.ready()) return;
    QDir().mkpath(m_dir);
    const auto file = m_dir + "index.json";
    QLockFile lock(file + ".lock");
    if (!lock.tryLock(100)) return;
    const auto saved = readObject(file);
    const auto now = QDateTime::currentSecsSinceEpoch();
    if (now - saved["asked"].toInteger() < 600) {
        // Left halfway, or another window has a newer list.
        const auto maps = saved["maps"].toObject();
        if (!m_complete || m_complete != newest(maps)) load(maps);
        return;
    }
    const auto old = saved["maps"].toObject();
    writeObject(file, {{"asked", now}, {"maps", old}});
    if (readObject(file)["asked"].toInteger() != now) return;
    const auto host = m_test.isEmpty() ? QString("https://api.rainviewer.com") : m_test;
    get(QUrl(host + "/public/weather-maps.json"), [this, file, now, old](QByteArray body) {
        const auto maps = QJsonDocument::fromJson(body).object();
        if (!maps.isEmpty()) writeObject(file, {{"asked", now}, {"maps", maps}});
        load(maps.isEmpty() ? old : maps);
        return !maps.isEmpty();
    });
}

void Radar::load(const QJsonObject &index) {
    const QUrl host(index["host"].toString());
    const auto past = index["radar"].toObject()["past"].toArray();
    const double lat = qDegreesToRadians(m_place["latitude"].toDouble());
    if (host.scheme() != "https" || host.authority() != "tilecache.rainviewer.com" || past.isEmpty() || qAbs(lat) > 1.484) {
        m_failed = true;
        emit changed();
        return;
    }
    // At zoom seven a 256px square around town touches at most four tiles.
    const double x = (180 + m_place["longitude"].toDouble()) / 360 * 128;
    const double y = (1 - std::asinh(std::tan(lat)) / M_PI) * 64;
    m_km = 40075.017 * std::cos(lat) / 128;
    static const QRegularExpression pathPattern("^/v2/radar/[a-zA-Z0-9_-]+$");
    for (int i = past.size() - 1; i >= 0 && m_pending.size() < 6; --i) {
        const auto row = past.at(i).toObject();
        const auto path = row["path"].toString();
        Frame frame{row["time"].toInteger(), {}};
        if (!pathPattern.match(path).hasMatch() || frame.time <= 0 || frame.time > QDateTime::currentSecsSinceEpoch()) continue;
        for (int a = qFloor(x - 0.5); a < x + 0.5; ++a) {
            for (int b = qFloor(y - 0.5); b < y + 0.5; ++b) {
                if (b < 0 || b >= 128) continue;
                const QString id = QString("%1/%2").arg((a + 128) % 128).arg(b);
                const auto url = (m_test.isEmpty() ? host.toString() : m_test) + path + "/256/7/" + id + "/2/1_1.png";
                const auto file = m_dir + path.section('/', -1) + "-" + QString(id).replace('/', '-') + ".png";
                frame.tiles << Tile{QUrl(url), file, (a - x) * 256 + 128, (b - y) * 256 + 128};
            }
        }
        m_pending << frame;
    }
    for (const auto &info : QDir(m_dir).entryInfoList({"*.png"}, QDir::Files))
        if (info.lastModified().secsTo(QDateTime::currentDateTime()) > 86400) QFile::remove(info.filePath());
    m_failed = m_pending.isEmpty();
    if (!m_failed) m_frames.clear();
    m_complete = 0;
    m_loading = newest(index);
    emit changed();
    if (!m_step.isActive()) next();
}

void Radar::next() {
    if (m_reply) return;
    while (!m_pending.isEmpty()) {
        const auto &frame = m_pending.first();
        QVariantList tiles;
        for (const auto &tile : frame.tiles) {
            if (!QFile::exists(tile.file)) {
                m_step.start();
                get(tile.url, [this, file = tile.file](QByteArray body) {
                    QBuffer buffer(&body);
                    buffer.open(QIODevice::ReadOnly);
                    QImageReader image(&buffer, "png");
                    QSaveFile out(file);
                    if (image.size() != QSize(256, 256) || image.read().isNull() || !out.open(QIODevice::WriteOnly)
                        || out.write(body) != body.size() || !out.commit()) {
                        m_failed = true;
                        m_pending.clear();
                        emit changed();
                        return false;
                    }
                    if (!m_step.isActive()) next();
                    return true;
                });
                return;
            }
            tiles << QVariantMap{{"url", QUrl::fromLocalFile(tile.file)}, {"x", tile.x}, {"y", tile.y}};
        }
        m_frames.prepend(QVariantMap{{"time", frame.time * 1000}, {"tiles", tiles}});
        m_pending.removeFirst();
        if (m_pending.isEmpty()) m_complete = m_loading;
        emit changed();
    }
}
