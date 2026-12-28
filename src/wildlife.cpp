#include "wildlife.h"

#include "jsonfile.h"
#include "weather.h"

#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>
#include <QRegularExpression>
#include <QUrlQuery>

#include <memory>
#include <utility>

Wildlife::Paths Wildlife::userPaths() {
    const QString home = QDir::homePath();
    Paths paths;
    paths.settings = qEnvironmentVariable("XDG_CONFIG_HOME", home + "/.config") + "/almanac/wildlife.json";
    paths.cache = qEnvironmentVariable("XDG_CACHE_HOME", home + "/.cache") + "/almanac/wildlife.json";
    return paths;
}

Wildlife::Wildlife(Weather *weather, const Paths &paths, QObject *parent) : QObject(parent), m_weather(weather), m_paths(paths) {
    m_network.setTransferTimeout(40000);
    m_on = readObject(m_paths.settings).value("on").toBool();
    load();
    connect(m_weather, &Weather::placeChanged, this, [this] {
        if (!m_key.isEmpty() && m_key == key())
            return;
        ++m_round;
        m_next = 0;
        m_resume = {};
        m_birds.clear();
        m_others.clear();
        m_key.clear();
        m_problem.clear();
        // Forgetting the town forgets what was looked up for it.
        if (m_weather->place().isEmpty())
            QFile::remove(m_paths.cache);
        emit changed();
    });
}

QString Wildlife::key() const {
    const QVariantMap place = m_weather->place();
    if (place.isEmpty())
        return {};
    return QDate::currentDate().toString("yyyy-MM") + QString(" %1 %2").arg(place.value("latitude").toDouble(), 0, 'f', 1).arg(place.value("longitude").toDouble(), 0, 'f', 1);
}

void Wildlife::load() {
    const QJsonObject cache = readObject(m_paths.cache);
    if (!m_on || key().isEmpty() || cache.value("key").toString() != key())
        return;
    m_key = key();
    m_birds = cache.value("birds").toArray().toVariantList();
    m_others = cache.value("others").toArray().toVariantList();
}

void Wildlife::store() const {
    writeObject(m_paths.cache, {{"key", m_key}, {"birds", QJsonArray::fromVariantList(m_birds)}, {"others", QJsonArray::fromVariantList(m_others)}});
}

void Wildlife::setOn(bool on) {
    if (on == m_on)
        return;
    m_on = on;
    writeObject(m_paths.settings, {{"on", on}});
    if (!on) {
        ++m_round;
        m_next = 0;
        m_resume = {};
        m_birds.clear();
        m_others.clear();
        m_key.clear();
        m_problem.clear();
        QFile::remove(m_paths.cache);
    }
    emit changed();
    refresh();
}

void Wildlife::ask(const QString &path, const QList<QPair<QString, QString>> &query, const std::function<void(const QByteArray &)> &done) {
    QUrl url(m_paths.service + path);
    QUrlQuery items;
    for (const auto &[name, value] : query)
        items.addQueryItem(name, value);
    url.setQuery(items);
    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::UserAgentHeader, "Almanac/0.1");
    ++m_waiting;
    QNetworkReply *reply = m_network.get(request);
    limitAnswer(reply, 8000000);
    connect(reply, &QNetworkReply::finished, this, [this, reply, done, round = m_round] {
        reply->deleteLater();
        --m_waiting;
        const bool ok = reply->error() == QNetworkReply::NoError;
        const auto data = ok ? reply->readAll() : QByteArray();
        if (!QJsonDocument::fromJson(data).object().value("results").isArray()) {
            m_retry.failed(reply);
            if (round == m_round) {
                m_problem = ok ? "inaturalist.org?" : reply->errorString().left(200);
                if (reply->url().path().contains("/taxa/"))
                    emit told(reply->url().fileName().toInt(), {}, {}, {});
            }
        } else if (round == m_round) {
            if (m_viewing)
                done(data);
            else
                m_resume = [done, data] { done(data); };
        } else {
            refresh();
        }
        if (reply->url().path().contains("/taxa/"))
            m_describing = 0;
        describeNext();
        emit changed();
    });
}

void Wildlife::askFor(const QString &classes, int limit, const std::function<void(const QVariantList &)> &done) {
    const QVariantMap place = m_weather->place();
    // Checked sightings of wild ones within 50 km.
    QList<QPair<QString, QString>> query{{"lat", QString::number(place.value("latitude").toDouble(), 'f', 1)}, {"lng", QString::number(place.value("longitude").toDouble(), 'f', 1)},
                                         {"radius", "50"}, {"iconic_taxa", classes}, {"quality_grade", "research"}, {"captive", "false"}, {"locale", "en"}, {"per_page", "200"}};
    auto forMonth = query;
    forMonth << qMakePair(QString("month"), QString::number(QDate::currentDate().month()));
    ask("/observations/species_counts", forMonth, [this, query, limit, done](const QByteArray &month) {
        ask("/observations/species_counts", query, [month, limit, done](const QByteArray &year) { done(species(month, year, limit)); });
    });
}

void Wildlife::setViewing(bool viewing) {
    m_viewing = viewing;
    if (!viewing)
        return;
    if (m_resume) {
        auto resume = std::exchange(m_resume, {});
        resume();
    }
    describeNext();
    refresh();
}

void Wildlife::describeNext() {
    if (m_next && m_viewing && !busy())
        describe(std::exchange(m_next, 0));
}

void Wildlife::refresh() {
    if (!m_viewing || !m_on || busy() || !m_retry.ready() || key().isEmpty() || key() == m_key)
        return;
    m_problem.clear();
    const QString wanted = key();
    auto birds = std::make_shared<QVariantList>();
    askFor("Aves", 24, [this, birds, wanted](const QVariantList &found) {
        *birds = found;
        askFor("Mammalia,Reptilia,Amphibia,Insecta", 24, [this, birds, wanted](const QVariantList &others) {
            m_birds = *birds;
            m_others = others;
            m_key = wanted;
            m_retry.success();
            store();
        });
    });
    emit changed();
}

QVariantList Wildlife::species(const QByteArray &month, const QByteArray &year, int limit) {
    QHash<int, int> whole;
    const QJsonArray all = QJsonDocument::fromJson(year).object().value("results").toArray();
    for (const QJsonValue &value : all)
        whole[value.toObject().value("taxon").toObject().value("id").toInt()] = value.toObject().value("count").toInt();
    QVariantList list;
    const QJsonArray now = QJsonDocument::fromJson(month).object().value("results").toArray();
    for (const QJsonValue &value : now) {
        const QJsonObject taxon = value.toObject().value("taxon").toObject();
        const int id = taxon.value("id").toInt(), count = value.toObject().value("count").toInt();
        const QString latin = taxon.value("name").toString().simplified().left(80), name = taxon.value("preferred_common_name").toString().simplified().left(80);
        // One without an English name is seldom what anybody is looking for.
        if (id <= 0 || name.isEmpty() || list.size() >= limit)
            continue;
        list << QVariantMap{{"id", id}, {"name", name.left(1).toUpper() + name.mid(1)}, {"latin", latin}, {"group", taxon.value("iconic_taxon_name").toString().left(20)},
                            {"count", count}, {"special", count >= 5 && whole.value(id) > 0 && count * 12.0 / whole.value(id) >= 2}};
    }
    return list;
}

QString Wildlife::plainWords(const QString &html) {
    QString text = html;
    text.remove(QRegularExpression("<[^>]*>"));
    for (const auto &[from, to] : {std::pair{"&amp;", "&"}, {"&quot;", "\""}, {"&#39;", "'"}, {"&nbsp;", " "}, {"&lt;", "<"}, {"&gt;", ">"}})
        text.replace(from, to);
    text = text.simplified();
    // It breaks off mid-sentence; end at the last whole one.
    if (text.endsWith("...") || text.endsWith(QChar(0x2026)) || text.size() > 900) {
        text = text.left(900);
        const int end = text.lastIndexOf(QRegularExpression("[a-z0-9)]\\.(?= [A-Z])"));
        if (end > 60)
            text = text.left(end + 2);
    }
    return text;
}

void Wildlife::describe(int id) {
    if (!m_on || !m_viewing || id <= 0 || !m_retry.ready()) {
        emit told(id, {}, {}, {});
        return;
    }
    if (busy()) {
        m_next = id == m_describing ? 0 : id;
        return;
    }
    m_describing = id;
    m_problem.clear();
    ask(QString("/taxa/%1").arg(id), {{"locale", "en"}}, [this, id](const QByteArray &json) {
        m_retry.success();
        const QJsonObject taxon = QJsonDocument::fromJson(json).object().value("results").toArray().at(0).toObject();
        static const QRegularExpression article("^https?://en\\.wikipedia\\.org/wiki/([^?#]+)$");
        const auto match = article.match(taxon.value("wikipedia_url").toString());
        const auto photo = taxon.value("default_photo").toObject();
        QVariantMap licensed;
        if (!photo["license_code"].toString().trimmed().isEmpty() && !photo["attribution"].toString().trimmed().isEmpty())
            licensed = {{"url", photo["medium_url"].toString()}, {"credit", photo["attribution"].toString()}};
        emit told(id, plainWords(taxon.value("wikipedia_summary").toString()), QUrl::fromPercentEncoding(match.captured(1).toUtf8()).replace('_', ' '), licensed);
    });
    emit changed();
}
