#include "tides.h"

#include "jsonfile.h"
#include "weather.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTimeZone>
#include <QUrlQuery>
#include <QtMath>

#include <algorithm>

namespace {
constexpr double hour = 3600000, day = 24 * hour;
// Beyond this another shore's tide says little.
constexpr double nearEnough = 80;

double km(double lat1, double lon1, double lat2, double lon2) {
    const double a = qDegreesToRadians(lat1), b = qDegreesToRadians(lat2);
    const double h = std::pow(std::sin((b - a) / 2), 2) + std::cos(a) * std::cos(b) * std::pow(std::sin(qDegreesToRadians(lon2 - lon1) / 2), 2);
    return 12742 * std::asin(std::min(1.0, std::sqrt(h)));
}

QVariantMap shown(const QVariantMap &station, double away) {
    return {{"id", station["id"]}, {"name", station["name"]}, {"state", station["state"]}, {"km", away}};
}
}

Tides::Paths Tides::userPaths() {
    const QString home = QDir::homePath();
    return {qEnvironmentVariable("XDG_CONFIG_HOME", home + "/.config") + "/almanac/tides.json",
            qEnvironmentVariable("XDG_CACHE_HOME", home + "/.cache") + "/almanac/tides.json"};
}

Tides::Tides(Weather *weather, const Paths &paths, QObject *parent) : QObject(parent), m_weather(weather), m_paths(paths) {
    m_network.setTransferTimeout(20000);
    m_network.setRedirectPolicy(QNetworkRequest::ManualRedirectPolicy);
    const auto saved = readObject(m_paths.settings);
    m_on = saved["on"].toBool();
    m_picked = saved["station"].toString();
    if (m_on)
        choose();
    connect(m_weather, &Weather::placeChanged, this, [this] {
        if (m_on) {
            choose();
            refresh();
        }
    });
}

void Tides::save() const { writeObject(m_paths.settings, {{"on", m_on}, {"station", m_picked}}); }

// The list comes with Almanac, so finding the nearest tells nobody where you are.
const QVariantList &Tides::stations() {
    if (m_stations.isEmpty())
        if (QFile file(":/stations.tsv"); file.open(QIODevice::ReadOnly))
            for (const QString &line : QString::fromUtf8(file.readAll()).split('\n', Qt::SkipEmptyParts)) {
                const auto part = line.split('\t');
                if (part.size() == 5)
                    m_stations << QVariantMap{{"id", part[0]}, {"name", part[1]}, {"state", part[2]}, {"latitude", part[3].toDouble()}, {"longitude", part[4].toDouble()}};
            }
    return m_stations;
}

// Which station or place to ask about, and what is already kept for it.
void Tides::choose() {
    const auto place = m_weather->place();
    const double lat = place["latitude"].toDouble(), lon = place["longitude"].toDouble();
    const QString before = m_key;
    m_station.clear();
    m_key.clear();
    double nearest = 1e9;
    QVariantMap best;
    if (!m_picked.isEmpty() || !place.isEmpty())
        for (const auto &row : stations()) {
            const auto station = row.toMap();
            const double away = place.isEmpty() ? 0 : km(lat, lon, station["latitude"].toDouble(), station["longitude"].toDouble());
            if (m_picked.isEmpty() ? away < nearest : station["id"] == m_picked) {
                nearest = away;
                best = station;
            }
        }
    if (!best.isEmpty() && (!m_picked.isEmpty() || nearest <= nearEnough)) {
        m_station = shown(best, nearest);
        m_key = "NOAA:" + best["id"].toString();
    } else if (!place.isEmpty() && place["country"].toString() != "US") {
        m_key = QString("Open-Meteo:%1,%2").arg(lat, 0, 'f', 2).arg(lon, 0, 'f', 2);
    }
    if (m_key != before) {
        const auto cache = readObject(m_paths.cache);
        const bool same = !m_key.isEmpty() && cache["key"].toString() == m_key;
        m_tides = same ? cache["tides"].toArray().toVariantList() : QVariantList();
        m_inland = same && cache["inland"].toBool();
        m_asked = same ? cache["asked"].toDouble() : 0;
        m_failed = false;
        m_retry = Retry();
    }
    emit changed();
}

void Tides::setOn(bool on) {
    if (on == m_on)
        return;
    m_on = on;
    save();
    if (on) {
        choose();
        refresh();
    } else {
        m_key.clear();
        m_station.clear();
        m_tides.clear();
        QFile::remove(m_paths.cache);
        emit changed();
    }
}

void Tides::view(bool visible) {
    m_viewing = qMax(0, m_viewing + (visible ? 1 : -1));
    if (visible)
        refresh();
}

void Tides::search(const QString &text) {
    m_found.clear();
    const QString wanted = text.simplified().left(60);
    if (wanted.size() > 1)
        for (const auto &row : stations()) {
            const auto station = row.toMap();
            if ((station["name"].toString() + ", " + station["state"].toString()).contains(wanted, Qt::CaseInsensitive))
                m_found << shown(station, 0);
            if (m_found.size() == 8)
                break;
        }
    emit foundChanged();
}

void Tides::pick(const QString &id) {
    m_picked = id;
    save();
    search({});
    choose();
    refresh();
}

void Tides::refresh() {
    if (!m_on || !m_viewing || m_busy || m_key.isEmpty() || !m_retry.ready())
        return;
    const double now = QDateTime::currentMSecsSinceEpoch(), age = now - m_asked;
    const bool noaa = !m_station.isEmpty();
    // NOAA's are worked out years ahead: ask again when two days are left. Sea levels are forecast daily.
    const double last = m_tides.isEmpty() ? 0 : m_tides.last().toMap()["time"].toDouble();
    if (age >= 0 && m_asked > 0 && (m_inland ? age < 30 * day : noaa ? last > now + 2 * day : age < day))
        return;
    QUrl url(noaa ? m_paths.noaa : m_paths.marine);
    QUrlQuery query;
    if (noaa) {
        query.setQueryItems({{"product", "predictions"}, {"station", m_station["id"].toString()},
                             {"begin_date", QDateTime::currentDateTimeUtc().addDays(-1).toString("yyyyMMdd")}, {"range", "264"}, {"datum", "MLLW"},
                             {"interval", "hilo"}, {"units", "metric"}, {"time_zone", "gmt"}, {"format", "json"}});
    } else {
        const auto at = m_key.section(':', 1).split(',');
        query.setQueryItems({{"latitude", at[0]}, {"longitude", at[1]}, {"hourly", "sea_level_height_msl"}, {"timezone", "GMT"}, {"past_days", "1"}, {"forecast_days", "8"}});
    }
    url.setQuery(query);
    QNetworkRequest request(url);
    request.setRawHeader("User-Agent", "Weather client");
    m_busy = true;
    auto *reply = m_network.get(request);
    limitAnswer(reply, 500000);
    connect(reply, &QNetworkReply::finished, this, [this, reply, noaa, key = m_key] {
        reply->deleteLater();
        m_busy = false;
        const auto body = reply->error() == QNetworkReply::NoError ? reply->readAll() : QByteArray();
        if (key != m_key) {
            refresh();
            emit changed();
            return;
        }
        bool sea = true;
        const auto tides = noaa ? predictions(body) : turns(body, &sea);
        if (tides.isEmpty() && sea) {
            m_failed = true;
            m_retry.failed(reply);
        } else {
            m_retry.success();
            m_failed = false;
            m_inland = !sea;
            m_tides = tides;
            m_asked = QDateTime::currentMSecsSinceEpoch();
            writeObject(m_paths.cache, {{"key", m_key}, {"asked", m_asked}, {"inland", m_inland}, {"tides", QJsonArray::fromVariantList(m_tides)}});
        }
        emit changed();
    });
    emit changed();
}

QVariantList Tides::predictions(const QByteArray &json) {
    QVariantList list;
    const auto rows = QJsonDocument::fromJson(json).object()["predictions"].toArray();
    for (const auto &value : rows) {
        const auto row = value.toObject();
        const auto time = QDateTime::fromString(row["t"].toString().replace(' ', 'T') + "Z", Qt::ISODate);
        bool ok;
        const double height = row["v"].toString().toDouble(&ok);
        const QString type = row["type"].toString();
        if (time.isValid() && ok && (type.startsWith('H') || type.startsWith('L')) && list.size() < 200)
            list << QVariantMap{{"time", double(time.toMSecsSinceEpoch())}, {"height", height}, {"high", type.startsWith('H')}};
    }
    return list;
}

// The turns in an hourly curve, placed between the hours by the parabola through three.
QVariantList Tides::turns(const QByteArray &json, bool *sea) {
    QVariantList list;
    const auto hourly = QJsonDocument::fromJson(json).object()["hourly"].toObject();
    const auto times = hourly["time"].toArray(), levels = hourly["sea_level_height_msl"].toArray();
    bool any = false;
    for (const auto &level : levels)
        any = any || level.isDouble();
    // A proper answer with nothing in it is dry land.
    if (sea)
        *sea = any || times.isEmpty();
    for (int i = 1; i + 1 < qMin(times.size(), levels.size()) && i < 1000; ++i) {
        if (!levels[i - 1].isDouble() || !levels[i].isDouble() || !levels[i + 1].isDouble())
            continue;
        const double a = levels[i - 1].toDouble(), b = levels[i].toDouble(), c = levels[i + 1].toDouble();
        const bool high = b > a && b >= c, low = b < a && b <= c;
        const auto time = QDateTime::fromString(times[i].toString() + "Z", Qt::ISODate);
        if ((!high && !low) || !time.isValid())
            continue;
        const double bend = a - 2 * b + c, shift = bend == 0 ? 0 : (a - c) / (2 * bend);
        list << QVariantMap{{"time", time.toMSecsSinceEpoch() + shift * hour}, {"height", b - (a - c) * shift / 4}, {"high", high}};
    }
    return list;
}
