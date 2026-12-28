#include "weather.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>
#include <QSaveFile>
#include <QUrlQuery>
#include <QtMath>

#include <algorithm>
#include <cmath>
#include <limits>

namespace {

constexpr double missing = std::numeric_limits<double>::quiet_NaN();

QJsonObject readObject(const QString &path) {
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? QJsonDocument::fromJson(file.readAll()).object() : QJsonObject();
}

QVariantMap validPlace(const QJsonObject &raw) {
    const double latitude = raw.value("latitude").toDouble(999), longitude = raw.value("longitude").toDouble(999);
    const QString name = raw.value("name").toString().simplified().left(100);
    if (name.isEmpty() || qAbs(latitude) > 90 || qAbs(longitude) > 180)
        return {};
    return {{"name", name}, {"region", raw.value("region").toString().simplified().left(100)},
            {"country", raw.value("country").toString().left(2).toUpper()},
            {"latitude", latitude}, {"longitude", longitude}};
}

// The value that `share` of the sorted list is at or below.
int at(const QList<int> &sorted, double share) {
    return sorted.at(qBound(0, int(std::lround(share * (sorted.size() - 1))), int(sorted.size() - 1)));
}

} // namespace

Weather::Paths Weather::userPaths() {
    const QString home = QDir::homePath();
    Paths paths;
    paths.settings = qEnvironmentVariable("XDG_CONFIG_HOME", home + "/.config") + "/almanac/place.json";
    paths.cache = qEnvironmentVariable("XDG_CACHE_HOME", home + "/.cache") + "/almanac/weather.json";
    paths.omarchyPlace = home + "/.local/state/omarchy/settings/weather.json";
    return paths;
}

Weather::Weather(const Paths &paths, QObject *parent) : QObject(parent), m_paths(paths) {
    m_network.setTransferTimeout(30000);
    load();
    refresh();
}

void Weather::load() {
    const QJsonObject saved = readObject(m_paths.settings);
    m_place = validPlace(saved);
    m_imperial = saved.value("imperial").toBool();
    const QJsonObject cache = readObject(m_paths.cache);
    if (m_place.isEmpty() || cache.value("latitude") != m_place.value("latitude").toDouble()
        || cache.value("longitude") != m_place.value("longitude").toDouble())
        return;
    m_climate = cache.value("climate").toObject().toVariantMap();
    if (readForecast(cache.value("forecast").toString().toUtf8()))
        m_updated = cache.value("updated").toDouble();
}

void Weather::save() const {
    const auto write = [](const QString &path, const QJsonObject &object) {
        QDir().mkpath(QFileInfo(path).path());
        QSaveFile file(path);
        file.setDirectWriteFallback(false);
        if (file.open(QIODevice::WriteOnly)) {
            file.write(QJsonDocument(object).toJson());
            file.commit();
        }
    };
    QJsonObject settings = QJsonObject::fromVariantMap(m_place);
    settings["imperial"] = m_imperial;
    write(m_paths.settings, settings);
}

void Weather::setImperial(bool imperial) {
    if (imperial == m_imperial)
        return;
    m_imperial = imperial;
    save();
    emit placeChanged();
}

QVariantMap Weather::omarchyPlace() const { return validPlace(readObject(m_paths.omarchyPlace)); }

void Weather::clearData() {
    ++m_round;
    m_now.clear();
    m_days.clear();
    m_rainBefore = m_updated = 0;
    m_climate.clear();
    m_problem.clear();
    QFile::remove(m_paths.cache);
}

void Weather::choose(const QVariantMap &place) {
    const QVariantMap valid = validPlace(QJsonObject::fromVariantMap(place));
    if (valid.isEmpty())
        return;
    m_place = valid;
    // About a kilometre: close enough for weather, and no closer than needed.
    for (const char *key : {"latitude", "longitude"})
        m_place[key] = std::round(m_place.value(key).toDouble() * 100) / 100;
    m_imperial = m_place.value("country").toString() == "US";
    m_found.clear();
    m_nothingFound = false;
    clearData();
    save();
    emit foundChanged();
    emit placeChanged();
    emit changed();
    refresh();
}

void Weather::forget() {
    m_place.clear();
    clearData();
    QFile::remove(m_paths.settings);
    emit placeChanged();
    emit changed();
}

void Weather::search(const QString &text) {
    if (m_search)
        m_search->abort();
    m_found.clear();
    m_nothingFound = false;
    emit foundChanged();
    if (text.trimmed().size() < 2)
        return;
    QUrl url(m_paths.searchUrl);
    QUrlQuery query;
    query.addQueryItem("name", QString::fromUtf8(QUrl::toPercentEncoding(text.trimmed().left(80))));
    query.addQueryItem("count", "6");
    url.setQuery(query);
    QNetworkReply *reply = m_network.get(QNetworkRequest(url));
    m_search = reply;
    connect(reply, &QNetworkReply::finished, this, [this, reply] {
        reply->deleteLater();
        if (reply != m_search || reply->error() == QNetworkReply::OperationCanceledError)
            return;
        if (reply->error() != QNetworkReply::NoError) {
            m_problem = reply->errorString().left(200);
            emit changed();
            return;
        }
        const QJsonArray results = QJsonDocument::fromJson(reply->read(200000)).object().value("results").toArray();
        for (const QJsonValue &value : results) {
            QJsonObject raw = value.toObject();
            QStringList region;
            for (const char *key : {"admin1", "country"})
                if (const QString part = raw.value(key).toString(); !part.isEmpty())
                    region << part;
            raw["region"] = region.join(", ");
            raw["country"] = raw.value("country_code");
            if (const QVariantMap place = validPlace(raw); !place.isEmpty() && m_found.size() < 6)
                m_found << place;
        }
        m_nothingFound = m_found.isEmpty();
        emit foundChanged();
    });
}

void Weather::refresh(bool evenIfFresh) {
    if (m_place.isEmpty() || busy())
        return;
    const double age = QDateTime::currentMSecsSinceEpoch() - m_updated;
    if (evenIfFresh || age > 3600000 || age < 0)
        askForecast();
    if (m_climate.isEmpty())
        askClimate();
}

void Weather::ask(const QUrl &url, qint64 limit, const std::function<bool(const QByteArray &)> &read) {
    ++m_waiting;
    emit busyChanged();
    QNetworkReply *reply = m_network.get(QNetworkRequest(url));
    connect(reply, &QNetworkReply::downloadProgress, reply, [reply, limit](qint64 received) {
        if (received > limit)
            reply->abort();
    });
    connect(reply, &QNetworkReply::finished, this, [this, reply, read, round = m_round] {
        reply->deleteLater();
        --m_waiting;
        emit busyChanged();
        if (round != m_round) {
            // The town changed while this was on its way; ask for the new one.
            refresh();
            return;
        }
        if (reply->error() != QNetworkReply::NoError) {
            m_problem = reply->errorString().left(200);
        } else if (!read(reply->readAll())) {
            m_problem = "open-meteo.com?";
        } else {
            m_problem.clear();
        }
        emit changed();
    });
}

void Weather::askForecast() {
    QUrl url(m_paths.forecastUrl);
    QUrlQuery query;
    query.addQueryItem("latitude", QString::number(m_place.value("latitude").toDouble(), 'f', 2));
    query.addQueryItem("longitude", QString::number(m_place.value("longitude").toDouble(), 'f', 2));
    query.addQueryItem("current", "temperature_2m,weather_code");
    query.addQueryItem("daily", "weather_code,temperature_2m_max,temperature_2m_min,precipitation_sum,precipitation_probability_max");
    query.addQueryItem("timezone", "auto");
    query.addQueryItem("forecast_days", "7");
    query.addQueryItem("past_days", "7");
    url.setQuery(query);
    ask(url, 500000, [this](const QByteArray &json) {
        if (!readForecast(json))
            return false;
        m_updated = QDateTime::currentMSecsSinceEpoch();
        QJsonObject cache = readObject(m_paths.cache);
        cache["latitude"] = m_place.value("latitude").toDouble();
        cache["longitude"] = m_place.value("longitude").toDouble();
        cache["updated"] = m_updated;
        cache["forecast"] = QString::fromUtf8(json);
        QDir().mkpath(QFileInfo(m_paths.cache).path());
        QSaveFile file(m_paths.cache);
        if (file.open(QIODevice::WriteOnly) && file.write(QJsonDocument(cache).toJson()) > 0)
            file.commit();
        return true;
    });
}

bool Weather::readForecast(const QByteArray &json) {
    const QJsonObject root = QJsonDocument::fromJson(json).object();
    const QJsonObject daily = root.value("daily").toObject(), current = root.value("current").toObject();
    const QJsonArray dates = daily.value("time").toArray();
    if (dates.isEmpty() || dates.size() > 60 || !current.value("temperature_2m").isDouble())
        return false;
    const auto number = [&](const char *key, int i) {
        const QJsonValue value = daily.value(key).toArray().at(i);
        return value.isDouble() ? value.toDouble() : missing;
    };
    // The town's own date, not the computer's: they can differ.
    const QDate today = QDate::fromString(current.value("time").toString().left(10), Qt::ISODate);
    QVariantList days;
    double before = 0;
    for (int i = 0; i < dates.size(); ++i) {
        const QDate date = QDate::fromString(dates.at(i).toString(), Qt::ISODate);
        const double rain = number("precipitation_sum", i), high = number("temperature_2m_max", i), low = number("temperature_2m_min", i);
        if (!date.isValid() || std::isnan(high) || std::isnan(low))
            continue;
        if (date < today) {
            before += std::isnan(rain) ? 0 : rain;
            continue;
        }
        const double chance = number("precipitation_probability_max", i), code = number("weather_code", i);
        days << QVariantMap{{"date", double(date.startOfDay().toMSecsSinceEpoch())}, {"high", high}, {"low", low},
                            {"code", std::isnan(code) ? 3 : int(code)}, {"rain", std::isnan(rain) ? 0 : rain},
                            {"chance", std::isnan(chance) ? 0 : chance}};
    }
    if (days.isEmpty())
        return false;
    m_days = days;
    m_rainBefore = before;
    m_now = {{"temperature", current.value("temperature_2m").toDouble()}, {"code", current.value("weather_code").toInt()}};
    return true;
}

void Weather::askClimate() {
    // Twenty whole years up to the last one.
    const int last = QDate::currentDate().year() - 1;
    QUrl url(m_paths.archiveUrl);
    QUrlQuery query;
    query.addQueryItem("latitude", QString::number(m_place.value("latitude").toDouble(), 'f', 2));
    query.addQueryItem("longitude", QString::number(m_place.value("longitude").toDouble(), 'f', 2));
    query.addQueryItem("start_date", QString("%1-01-01").arg(last - 19));
    query.addQueryItem("end_date", QString("%1-12-31").arg(last));
    query.addQueryItem("daily", "temperature_2m_min");
    query.addQueryItem("timezone", "auto");
    url.setQuery(query);
    ask(url, 3000000, [this](const QByteArray &json) { return readArchive(json); });
}

bool Weather::readArchive(const QByteArray &json) {
    const QJsonObject daily = QJsonDocument::fromJson(json).object().value("daily").toObject();
    const QDate start = QDate::fromString(daily.value("time").toArray().at(0).toString(), Qt::ISODate);
    QList<double> lows;
    for (const QJsonValue &value : daily.value("temperature_2m_min").toArray())
        lows << (value.isDouble() ? value.toDouble() : missing);
    const QVariantMap climate = climateFrom(start, lows, m_place.value("latitude").toDouble() < 0);
    if (climate.isEmpty())
        return false;
    m_climate = climate;
    QJsonObject cache = readObject(m_paths.cache);
    cache["latitude"] = m_place.value("latitude").toDouble();
    cache["longitude"] = m_place.value("longitude").toDouble();
    cache["climate"] = QJsonObject::fromVariantMap(climate);
    QDir().mkpath(QFileInfo(m_paths.cache).path());
    QSaveFile file(m_paths.cache);
    if (file.open(QIODevice::WriteOnly) && file.write(QJsonDocument(cache).toJson()) > 0)
        file.commit();
    return true;
}

QVariantMap Weather::climateFrom(const QDate &start, const QList<double> &lows, bool south) {
    if (!start.isValid() || lows.size() < 365)
        return {};
    // By year: the last frost of spring and the first of autumn. In the south
    // spring is in the second half of the year and autumn in the first.
    QMap<int, int> spring, autumn;
    QMap<int, double> coldest;
    for (int i = 0; i < lows.size(); ++i) {
        const double low = lows.at(i);
        if (std::isnan(low))
            continue;
        const QDate date = start.addDays(i);
        // Counted as in a year without 29 February, so a date is one number.
        const int year = date.year();
        const int day = date.dayOfYear() - (QDate::isLeapYear(year) && date.month() > 2 ? 1 : 0);
        coldest[year] = coldest.contains(year) ? std::min(coldest[year], low) : low;
        if (low > 0)
            continue;
        const bool firstHalf = date.month() <= 6;
        if (firstHalf != south)
            spring[year] = std::max(spring.value(year, 0), day);
        else
            autumn[year] = std::min(autumn.value(year, 999), day);
    }
    const int years = coldest.size();
    if (years == 0)
        return {};
    double sum = 0;
    for (double low : std::as_const(coldest))
        sum += low;
    QList<int> last = spring.values(), first = autumn.values();
    std::sort(last.begin(), last.end());
    std::sort(first.begin(), first.end());
    QVariantMap climate{{"years", years}, {"frostYears", int(std::max(last.size(), first.size()))},
                        {"coldest", sum / years}, {"zone", zoneOf(sum / years)}};
    if (last.size() * 2 >= years && first.size() * 2 >= years) {
        climate["lastFrost"] = at(last, 0.5);
        climate["lastFrostLate"] = at(last, 0.9);
        climate["firstFrost"] = at(first, 0.5);
        climate["firstFrostEarly"] = at(first, 0.1);
    }
    return climate;
}

// The US hardiness scale: ten Fahrenheit degrees a zone from -60, halves a and b.
QString Weather::zoneOf(double celsius) {
    const double fahrenheit = celsius * 9 / 5 + 32;
    const int half = qBound(0, int(std::floor((fahrenheit + 60) / 5)), 25);
    return QString::number(half / 2 + 1) + (half % 2 ? "b" : "a");
}
