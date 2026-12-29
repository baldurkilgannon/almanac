#include "weather.h"

#include "jsonfile.h"
#include "paths.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QLockFile>
#include <QProcess>
#include <QStandardPaths>
#include <QHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>
#include <QUrlQuery>
#include <QtMath>

#include <algorithm>
#include <cmath>
#include <limits>

#ifdef Q_OS_WIN
#include <qt_windows.h>
#include <wincred.h>
#endif

namespace {

// Qt takes an empty name for the computer's own zone.
QTimeZone zoneNamed(const QString &name) { return name.isEmpty() ? QTimeZone() : QTimeZone(name.toUtf8()); }

QVariantMap validPlace(const QJsonObject &raw) {
    const double latitude = raw.value("latitude").toDouble(999), longitude = raw.value("longitude").toDouble(999);
    const QString name = raw.value("name").toString().simplified().left(100);
    if (name.isEmpty() || qAbs(latitude) > 90 || qAbs(longitude) > 180)
        return {};
    QVariantMap place{{"name", name}, {"region", raw.value("region").toString().simplified().left(100)},
                      {"country", raw.value("country").toString().left(2).toUpper()},
                      {"latitude", latitude}, {"longitude", longitude}};
    if (const QString zone = raw.value("zone").toString(); zoneNamed(zone).isValid())
        place["zone"] = zone;
    return place;
}

// The value that `share` of the sorted list is at or below.
int at(const QList<int> &sorted, double share) {
    return sorted.at(qBound(0, int(std::lround(share * (sorted.size() - 1))), int(sorted.size() - 1)));
}

} // namespace

Weather::Paths Weather::userPaths() {
    Paths paths;
    paths.settings = Places::config() + "/place.json";
    paths.cache = Places::cache() + "/weather.json";
    paths.state = Places::state();
#ifndef Q_OS_WIN
    paths.omarchyPlace = Places::omarchyState() + "/settings/weather.json";
#endif
    return paths;
}

Weather::Weather(const Paths &paths, QObject *parent) : QObject(parent), m_paths(paths) {
    m_network.setTransferTimeout(30000);
    m_network.setRedirectPolicy(QNetworkRequest::ManualRedirectPolicy);
    m_timer.setInterval(60000);
    connect(&m_timer, &QTimer::timeout, this, [this] { refresh(); });
    m_timer.start();
    load();
}

void Weather::load() {
    const QJsonObject saved = readObject(m_paths.settings);
    m_place = validPlace(saved);
    m_zone = zoneNamed(m_place.value("zone").toString());
    m_imperial = saved.value("imperial").toBool();
    const auto options = readObject(m_paths.settings + ".options");
    const auto name = options["source"].toString();
    if (Provider::find(name)) m_source = name;
    m_keyed = options["keyed"].toBool();
    m_sharing = options["sharing"].toBool();
    m_sites = options["sites"].toArray().toVariantList();
    m_radar.setup(m_paths.settings, m_paths.cache, m_paths.testRoot, m_place);
    if (m_keyed) secret({});
    const QJsonObject cache = readObject(m_paths.cache);
    if (m_place.isEmpty() || cache.value("latitude") != m_place.value("latitude").toDouble()
        || cache.value("longitude") != m_place.value("longitude").toDouble())
        return;
    const auto climate = cache.value("climate").toObject();
    if (climate.value("years").toInt() > 0 && !climate.value("zone").toString().isEmpty())
        m_climate = climate.toVariantMap();
    if (cache["source"].toString("Open-Meteo") != m_source) return;
    if (cache.contains("forecast")) {
        Forecast old;
        if (!Provider::find("Open-Meteo")->decode(QJsonDocument::fromJson(cache["forecast"].toString().toUtf8()).object(), old))
            return;
        accept(old);
    } else {
        if (const QTimeZone zone = zoneNamed(cache["zone"].toString()); zone.isValid())
            m_zone = zone;
        m_days = cache["days"].toArray().toVariantList();
        m_hours = cache["hours"].toArray().toVariantList();
        m_now = cache["now"].toObject().toVariantMap();
        m_rainBefore = cache["before"].toDouble(qQNaN());
        m_past = cache["past"].toArray().toVariantList();
    }
    if (!m_hours.isEmpty() && !m_days.isEmpty())
        m_updated = cache["updated"].toDouble();
}

void Weather::save() const {
    QJsonObject settings = QJsonObject::fromVariantMap(m_place);
    settings["imperial"] = m_imperial;
    writeObject(m_paths.settings, settings);
}

void Weather::saveCache() const {
    writeObject(m_paths.cache, {{"latitude", m_place.value("latitude").toDouble()}, {"longitude", m_place.value("longitude").toDouble()},
                                {"climate", QJsonObject::fromVariantMap(m_climate)}, {"source", m_source},
                                {"now", QJsonObject::fromVariantMap(m_now)}, {"days", QJsonArray::fromVariantList(m_days)},
                                {"hours", QJsonArray::fromVariantList(m_hours)}, {"zone", QString::fromUtf8(m_zone.id())},
                                {"before", m_rainBefore}, {"past", QJsonArray::fromVariantList(m_past)}, {"updated", m_updated}});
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
    // The town's own, so its sun and moon are right before any forecast is.
    m_zone = zoneNamed(m_place.value("zone").toString());
    if (m_sharing) QFile::remove(m_paths.state + "/weather.json");
    m_radar.setPlace(m_place);
    m_now.clear();
    m_days.clear();
    m_hours.clear();
    m_rainBefore = qQNaN();
    m_past.clear();
    m_updated = 0;
    m_climate.clear();
    m_forecastProblem.clear();
    m_archiveProblem.clear();
    search({});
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
    clearData();
    save();
    m_notice.clear();
    if (m_source == "NWS" && m_place["country"] != "US") {
        m_source = "Open-Meteo";
        saveOptions();
        m_notice = tr("The National Weather Service covers US towns only.");
    }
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
    const QString term = text.trimmed().left(80);
    if (m_search) {
        if (!term.isEmpty() && m_search->property("term").toString() == term)
            return;
        auto reply = m_search.data();
        m_search.clear();
        reply->abort();
    }
    if (!term.isEmpty() && (!m_foreground || !m_searchRetry.ready()))
        return;
    m_searchFailed = false;
    m_found.clear();
    m_nothingFound = false;
    emit foundChanged();
    if (term.size() < 2)
        return;
    QUrl url(m_paths.searchUrl);
    QUrlQuery query;
    query.addQueryItem("name", QString::fromUtf8(QUrl::toPercentEncoding(term)));
    query.addQueryItem("count", "6");
    url.setQuery(query);
    QNetworkReply *reply = m_network.get(QNetworkRequest(url));
    limitAnswer(reply, 200000);
    reply->setProperty("term", term);
    m_search = reply;
    connect(reply, &QNetworkReply::finished, this, [this, reply] {
        reply->deleteLater();
        if (reply != m_search)
            return;
        m_search.clear();
        const bool ok = reply->error() == QNetworkReply::NoError;
        const auto document = ok ? QJsonDocument::fromJson(reply->readAll()) : QJsonDocument();
        const auto data = document.object();
        if (!document.isObject() || data.contains("error") || (data.contains("results") && !data.value("results").isArray())) {
            m_searchRetry.failed(reply);
            m_searchFailed = true;
            emit foundChanged();
            return;
        }
        m_searchRetry.success();
        const QJsonArray results = data.value("results").toArray();
        for (const QJsonValue &value : results) {
            QJsonObject raw = value.toObject();
            QStringList region;
            for (const char *key : {"admin1", "country"})
                if (const QString part = raw.value(key).toString(); !part.isEmpty())
                    region << part;
            raw["region"] = region.join(", ");
            raw["country"] = raw.value("country_code");
            raw["zone"] = raw.value("timezone");
            if (const QVariantMap place = validPlace(raw); !place.isEmpty() && m_found.size() < 6)
                m_found << place;
        }
        m_nothingFound = m_found.isEmpty();
        emit foundChanged();
    });
}

void Weather::setForeground(bool active) {
    m_foreground = active;
    if (active)
        refresh();
}

bool Weather::zoned() const { return m_zone.isValid() || m_now.contains("offset"); }

// At the town's midnight today becomes the week before, though the forecast is still fresh.
void Weather::advance() {
    if (!zoned())
        return;
    // One that has run out altogether stays as it is, for its age to be seen.
    const double today = std::floor(wall(QDateTime::currentMSecsSinceEpoch()) / 86400000) * 86400000;
    if (m_days.isEmpty() || m_days.first().toMap()["date"].toDouble() >= today || m_days.last().toMap()["date"].toDouble() < today)
        return;
    remember(m_days, today);
    while (m_days.first().toMap()["date"].toDouble() < today)
        m_days.removeFirst();
    emit changed();
}

// Those of `days` that are over join the week before today, which is all that is kept.
void Weather::remember(const QVariantList &days, double today) {
    for (const QVariant &value : days) {
        const QVariantMap day = value.toMap();
        if (day["date"].toDouble() >= today)
            continue;
        QVariantMap gone;
        for (const char *key : {"date", "high", "rain"})
            if (day.contains(key))
                gone[key] = day[key];
        m_past << gone;
    }
    m_past.removeIf([&](const QVariant &day) { return day.toMap()["date"].toDouble() < today - 7 * 86400000.0; });
    // The week's rain is only said when every day of it is known.
    double rain = 0;
    int known = 0;
    for (const QVariant &day : std::as_const(m_past))
        if (const QVariantMap one = day.toMap(); one.contains("rain"))
            rain += one["rain"].toDouble(), ++known;
    m_rainBefore = known == 7 ? rain : qQNaN();
}

void Weather::refresh(bool evenIfFresh) {
    advance();
    if (!m_foreground || m_place.isEmpty() || busy())
        return;
    const double age = QDateTime::currentMSecsSinceEpoch() - m_updated;
    const auto told = [](const Retry &retry) { return !retry.ready() && retry.told(); };
    if (m_forecastRetry.ready() && !told(m_tests[m_source].retry) && ((evenIfFresh && m_archiveProblem.isEmpty()) || age >= 3600000 || age < 0))
        askForecast(evenIfFresh || m_updated == 0);
    // Estimates from before the months were kept are asked for once more.
    if (!m_climate.contains("warmth") && m_archiveRetry.ready())
        askClimate();
}

void Weather::ask(Retry &retry, QString &problem, const QUrl &url, qint64 limit, const std::function<bool(const QByteArray &)> &read, bool last) {
    ++m_waiting;
    emit busyChanged();
    QNetworkRequest request(url);
    request.setRawHeader("User-Agent", "Weather client");
    QNetworkReply *reply = m_network.get(request);
    limitAnswer(reply, limit);
    connect(reply, &QNetworkReply::finished, this, [this, reply, read, last, &retry, &problem, round = m_round] {
        reply->deleteLater();
        --m_waiting;
        const bool ok = reply->error() == QNetworkReply::NoError
            && reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt() == 200;
        if (round == m_round && (!ok || !read(reply->readAll()))) {
            retry.failed(reply);
            // Qt includes the request URL in errorString, including any key.
            problem = tr("Couldn't get the weather. Wait a while and try again.");
            // A source that fails its test leaves the one in use alone.
            if (&problem == &m_testProblem)
                m_notice = tr("That didn't work, so your source stays as it was. Check the key and try again.");
        } else if (round == m_round && last) { // earlier steps say nothing of the whole
            retry.success();
            problem.clear();
        }
        emit busyChanged();
        if (round != m_round)
            refresh();
        emit changed();
    });
}

// Keep wall-clock fields on a UTC scale so the computer's DST gaps never change them.
double Weather::townHour(double ms) const {
    const auto time = QDateTime::fromMSecsSinceEpoch(qint64(ms), QTimeZone::UTC);
    const int offset = m_zone.isValid() ? m_zone.offsetFromUtc(time) : m_now.value("offset").toInt();
    return std::floor((ms + offset * 1000.0) / 3600000) * 3600000;
}

// Between a moment and the town's clock, written as if it were UTC.
double Weather::wall(double ms) const {
    const auto time = QDateTime::fromMSecsSinceEpoch(qint64(ms), QTimeZone::UTC);
    const int offset = m_zone.isValid() ? m_zone.offsetFromUtc(time)
        : m_now.contains("offset") ? m_now.value("offset").toInt() : QTimeZone::systemTimeZone().offsetFromUtc(time);
    return ms + offset * 1000.0;
}

double Weather::real(double wallMs) const {
    const double guess = wallMs - (wall(wallMs) - wallMs);
    return wallMs - (wall(guess) - guess);
}

QString Weather::clock(double ms) const {
    // Few fonts have the thin space some languages put before AM and PM; one borrowed for it makes the line taller.
    return QLocale().toString(QDateTime::fromMSecsSinceEpoch(qint64(ms), QTimeZone::UTC).time(), QLocale::ShortFormat).replace(QChar(0x202f), QChar(0xa0));
}

QString Weather::dayName(double ms, const QString &format) const {
    return QLocale().toString(QDateTime::fromMSecsSinceEpoch(qint64(ms), QTimeZone::UTC).date(), format);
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
    query.addQueryItem("daily", "temperature_2m_min,temperature_2m_max,precipitation_sum");
    query.addQueryItem("timezone", "auto");
    url.setQuery(query);
    ask(m_archiveRetry, m_archiveProblem, url, 3000000, [this](const QByteArray &json) { return readArchive(json); });
}

bool Weather::readArchive(const QByteArray &json) {
    const QJsonObject daily = QJsonDocument::fromJson(json).object().value("daily").toObject();
    const QDate start = QDate::fromString(daily.value("time").toArray().at(0).toString(), Qt::ISODate);
    if (daily.value("time").toArray().size() != daily.value("temperature_2m_min").toArray().size())
        return false;
    const auto numbers = [&](const char *key) {
        QList<double> list;
        for (const QJsonValue &value : daily.value(key).toArray())
            list << (value.isDouble() ? value.toDouble() : qQNaN());
        return list;
    };
    const QList<double> lows = numbers("temperature_2m_min"), highs = numbers("temperature_2m_max");
    QVariantMap climate = climateFrom(start, lows, m_place.value("latitude").toDouble() < 0);
    if (climate.isEmpty())
        return false;
    // The usual warmth of each month, and its rain; empty if the archive lacks them.
    QList<double> means;
    for (int i = 0; i < lows.size() && i < highs.size(); ++i)
        means << (lows[i] + highs[i]) / 2;
    climate["warmth"] = monthly(start, means, 1);
    climate["rain"] = monthly(start, numbers("precipitation_sum"), 365.25 / 12);
    m_climate = climate;
    saveCache();
    return true;
}

QVariantList Weather::monthly(const QDate &start, const QList<double> &days, double times) {
    double sum[12] = {};
    int count[12] = {};
    for (int i = 0; start.isValid() && i < days.size(); ++i)
        if (!std::isnan(days[i])) {
            const int month = start.addDays(i).month() - 1;
            sum[month] += days[i];
            ++count[month];
        }
    QVariantList list;
    for (int month = 0; month < 12; ++month) {
        if (count[month] < 20)
            return {};
        list << sum[month] / count[month] * times;
    }
    return list;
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

void Weather::accept(const Forecast &forecast) {
    const QVariantList before = m_days;
    m_now = forecast.now;
    m_days = forecast.days;
    m_hours = forecast.hours;
    if (forecast.zone.isValid())
        m_zone = forecast.zone;
    m_rainBefore = forecast.rainBefore;
    if (!forecast.past.isEmpty()) {
        m_past = forecast.past;
    } else if (!m_days.isEmpty()) {
        // This source doesn't tell of days gone by, so those seen here are kept.
        remember(before, m_days.first().toMap()["date"].toDouble());
    }
}

void Weather::saveOptions() const {
    writeObject(m_paths.settings + ".options", {{"source", m_source}, {"keyed", m_keyed},
        {"sharing", m_sharing}, {"sites", QJsonArray::fromVariantList(m_sites)}});
}

void Weather::notify(const QString &message) {
    m_notice = message;
    emit changed();
}

// Count attempts before sending, including failed key tests and concurrent windows.
// What the user asks for needn't wait, but still counts towards the day's limit.
bool Weather::reserve(const Provider &provider, bool keyed, bool asked) {
    const QString file = m_paths.state + "/requests.json";
    QDir().mkpath(m_paths.state);
    QLockFile lock(file + ".lock");
    if (!lock.tryLock(100)) return false;
    auto all = readObject(file);
    if (all.isEmpty() && QFile::exists(file)) return false;
    auto entry = all[provider.name].toObject();
    const auto now = QDateTime::currentDateTimeUtc();
    const auto day = now.date().toString(Qt::ISODate);
    const int calls = entry["day"].toString() == day ? entry["calls"].toInt() : 0;
    const qint64 since = now.toSecsSinceEpoch() - entry["last"].toInteger();
    if ((!asked && since >= 0 && since < provider.interval) || (keyed && calls >= 100))
        return false;
    all[provider.name] = QJsonObject{{"day", day}, {"last", now.toSecsSinceEpoch()}, {"calls", calls + int(keyed)}};
    writeObject(file, all);
    return readObject(file) == all;
}

void Weather::askForecast(bool asked) {
    if (m_keyed && m_key.isEmpty()) {
        notify(tr("Enter the key again."));
        return;
    }
    requestSource(m_source, m_key, false, asked);
}

void Weather::useSource(const QString &name, const QString &key) {
    if (!Provider::find(name) || busy() || m_place.isEmpty() || !m_foreground) return;
    if (key.isEmpty() && name != "Open-Meteo" && name != "NWS") return;
    if (name == "NWS" && !key.isEmpty()) return;
    // A mistyped key can be put right at once, unless the service said to wait.
    auto &test = m_tests[name];
    const bool limited = name == m_source && !m_forecastRetry.ready() && m_forecastRetry.told();
    if (limited || (!test.retry.ready() && (test.retry.told() || test.key == key))) {
        notify(tr("That source didn't answer. Wait a while before testing it again."));
        return;
    }
    test.key = key;
    requestSource(name, key, true, true);
}

void Weather::requestSource(const QString &name, const QString &key, bool testing, bool asked) {
    const Provider &provider = *Provider::find(name);
    if (name == "NWS" && m_place.value("country") != "US") {
        notify(tr("The National Weather Service covers US towns only."));
        return;
    }
    if (!reserve(provider, !key.isEmpty(), asked)) {
        if (asked)
            notify(tr("No more requests to this source today, so your plan isn't used up."));
        return;
    }
    if (testing)
        notify({});
    const auto lat = QString::number(m_place["latitude"].toDouble(), 'f', 2);
    const auto lon = QString::number(m_place["longitude"].toDouble(), 'f', 2);
    const auto encoded = QString::fromLatin1(QUrl::toPercentEncoding(key));
    const auto test = m_paths.testRoot;
    QUrl url;
    if (name == "Open-Meteo") {
        url = QUrl(!test.isEmpty() ? test + "/forecast" : key.isEmpty() ? provider.endpoint
            : "https://customer-api.open-meteo.com/v1/forecast");
        QUrlQuery query;
        query.addQueryItem("latitude", QString::number(m_place.value("latitude").toDouble(), 'f', 2));
        query.addQueryItem("longitude", QString::number(m_place.value("longitude").toDouble(), 'f', 2));
        query.addQueryItem("current", "temperature_2m,weather_code,is_day");
        query.addQueryItem("daily", "weather_code,temperature_2m_max,temperature_2m_min,precipitation_sum,precipitation_probability_max,"
                                    "apparent_temperature_max,apparent_temperature_min,wind_speed_10m_max,wind_direction_10m_dominant,wind_gusts_10m_max,uv_index_max,sunrise,sunset");
        query.addQueryItem("hourly", "temperature_2m,weather_code,precipitation_probability,relative_humidity_2m,is_day,wind_speed_10m,wind_direction_10m,wind_gusts_10m,pressure_msl,snow_depth,"
                                     "apparent_temperature,dew_point_2m,cloud_cover,precipitation");
        query.addQueryItem("timezone", "auto");
        query.addQueryItem("forecast_days", "10");
        query.addQueryItem("past_days", "7");
        if (!key.isEmpty()) query.addQueryItem("apikey", encoded);
        url.setQuery(query);
    } else if (name == "OpenWeather") {
        url = QUrl((test.isEmpty() ? provider.endpoint : test + "/onecall") + "?lat=" + lat + "&lon=" + lon
            + "&units=metric&exclude=minutely,alerts&appid=" + encoded);
    } else if (name == "Pirate Weather") {
        url = QUrl((test.isEmpty() ? provider.endpoint : test + "/pirate/") + encoded + "/" + lat + "," + lon + "?units=si");
    } else {
        url = QUrl((test.isEmpty() ? provider.endpoint : test + "/points/") + lat + "," + lon);
    }
    ask(testing ? m_tests[name].retry : m_forecastRetry, testing ? m_testProblem : m_forecastProblem, url, 1500000, [this, name, key, testing](const QByteArray &json) {
        const auto root = QJsonDocument::fromJson(json).object();
        if (name == "NWS") {
            const auto point = root["properties"].toObject();
            for (QString field : {"forecast", "forecastHourly"}) {
                const QUrl link(point[field].toString(), QUrl::StrictMode);
                if (!link.isValid() || link.scheme() != "https" || link.authority() != "api.weather.gov") return false;
            }
            national(point, testing);
            return true;
        }
        Forecast forecast;
        if (!Provider::find(name)->decode(root, forecast)) return false;
        accept(forecast);
#ifdef Q_OS_WIN
        if (testing && m_keyed && (name != m_source || key.isEmpty()))
            removeKey();
#endif
        moveTo(name);
        m_updated = QDateTime::currentMSecsSinceEpoch();
        if (testing) {
            m_key = key;
            m_keyed = !key.isEmpty();
            m_temporaryKey = false;
            m_forecastProblem.clear();
            saveOptions();
            notify(tr("Forecast updated."));
            if (m_keyed) secret(key);
        }
        saveCache();
        publish();
        return true;
    }, name != "NWS");
}

// The wait of the source left behind stays with it.
void Weather::moveTo(const QString &name) {
    if (name == m_source)
        return;
    m_tests[m_source].retry.join(m_forecastRetry);
    m_forecastRetry = {};
    m_source = name;
}

void Weather::national(const QJsonObject &point, bool testing) {
    auto link = [&](QString field) {
        const QUrl url(point[field].toString());
        return m_paths.testRoot.isEmpty() ? url : QUrl(m_paths.testRoot + url.path());
    };
    const auto hourly = link("forecastHourly");
    Retry &retry = testing ? m_tests["NWS"].retry : m_forecastRetry;
    QString &problem = testing ? m_testProblem : m_forecastProblem;
    ask(retry, problem, link("forecast"), 500000, [this, point, hourly, testing, &retry, &problem](const QByteArray &json) {
        const auto daily = QJsonDocument::fromJson(json).object()["properties"].toObject()["periods"].toArray();
        if (daily.isEmpty()) return false;
        ask(retry, problem, hourly, 1500000, [this, point, daily, testing](const QByteArray &json) {
            const QJsonValue hours = QJsonDocument::fromJson(json).object()["properties"].toObject()["periods"];
            Forecast forecast;
            if (!Provider::find("NWS")->decode({{"timeZone", point["timeZone"]}, {"forecast", daily}, {"forecastHourly", hours}}, forecast))
                return false;
            accept(forecast);
#ifdef Q_OS_WIN
            if (m_keyed)
                removeKey();
#endif
            moveTo("NWS");
            m_key.clear();
            m_keyed = m_temporaryKey = false;
            m_updated = QDateTime::currentMSecsSinceEpoch();
            saveOptions();
            saveCache();
            publish();
            m_forecastProblem.clear();
            if (testing)
                notify(tr("Forecast updated."));
            return true;
        });
        return true;
    }, false);
}

// Keep the key off the command line and discard diagnostics from the helper.
#ifdef Q_OS_WIN
void Weather::removeKey() {
    const auto target = (m_paths.credentialPrefix + m_source).toStdWString();
    CredDeleteW(target.c_str(), CRED_TYPE_GENERIC, 0);
}
#endif

void Weather::secret(const QString &key) {
#ifdef Q_OS_WIN
    auto target = (m_paths.credentialPrefix + m_source).toStdWString();
    if (!key.isEmpty()) {
        auto bytes = key.toUtf8();
        CREDENTIALW entry{};
        entry.Type = CRED_TYPE_GENERIC;
        entry.TargetName = target.data();
        entry.CredentialBlob = reinterpret_cast<BYTE *>(bytes.data());
        entry.CredentialBlobSize = bytes.size();
        entry.Persist = CRED_PERSIST_LOCAL_MACHINE;
        m_temporaryKey = !CredWriteW(&entry, 0);
        if (m_temporaryKey)
            removeKey();
    } else {
        PCREDENTIALW entry = nullptr;
        if (CredReadW(target.c_str(), CRED_TYPE_GENERIC, 0, &entry)) {
            m_key = QString::fromUtf8(reinterpret_cast<char *>(entry->CredentialBlob), entry->CredentialBlobSize);
            CredFree(entry);
        }
        m_temporaryKey = m_key.isEmpty();
    }
#else
    const bool store = !key.isEmpty();
    const auto program = QStandardPaths::findExecutable(m_paths.secretTool);
    if (program.isEmpty()) {
        m_temporaryKey = true;
        return;
    }
    QStringList args = store ? QStringList{"store", "--label=Almanac weather"} : QStringList{"lookup"};
    args << "application" << "almanac" << "provider" << m_source;
    auto *process = new QProcess(this);
    process->setStandardErrorFile(QProcess::nullDevice());
    ++m_waiting;
    emit busyChanged();
    auto done = [this, process, store](bool ok) {
        if (!store && ok) m_key = QString::fromUtf8(process->readAllStandardOutput()).trimmed();
        process->deleteLater();
        m_temporaryKey = !ok || m_key.isEmpty();
        --m_waiting;
        emit busyChanged();
        emit changed();
        if (!store) refresh();
    };
    connect(process, &QProcess::finished, this, [done](int code, QProcess::ExitStatus status) {
        done(!code && status == QProcess::NormalExit);
    });
    connect(process, &QProcess::errorOccurred, this, [done](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart) done(false);
    });
    QTimer::singleShot(15000, process, &QProcess::kill);
    process->start(program, args);
    if (store) process->write(key.toUtf8());
    process->closeWriteChannel();
#endif
}

void Weather::setSharing(bool on) {
    m_sharing = on;
    saveOptions();
    if (on) publish();
    else QFile::remove(m_paths.state + "/weather.json");
    emit changed();
}

void Weather::publish() {
    if (!m_sharing || m_days.isEmpty()) return;
    const auto hour = townHour(m_updated);
    QVariantList next;
    for (const auto &row : m_hours) {
        if (row.toMap()["time"].toDouble() >= hour) next << row;
        if (next.size() == 12) break;
    }
    QJsonObject state{{"source", m_source}, {"updated", m_updated}, {"now", QJsonObject::fromVariantMap(m_now)},
                      {"today", QJsonObject::fromVariantMap(m_days.first().toMap())}, {"hours", QJsonArray::fromVariantList(next)}};
    QDir().mkpath(m_paths.state);
    QSaveFile file(m_paths.state + "/weather.json");
    const auto body = QJsonDocument(state).toJson(QJsonDocument::Compact);
    if (!file.open(QIODevice::WriteOnly) || !ownerOnly(file)
        || file.write(body) != body.size() || !file.commit())
        notify(tr("Could not save the forecast."));
}

void Weather::shareTown() {
    if (m_place.isEmpty() || m_place["country"].toString().size() != 2) return;
    auto *process = new QProcess(this);
    process->setStandardOutputFile(QProcess::nullDevice());
    process->setStandardErrorFile(QProcess::nullDevice());
    auto done = [this, process](bool ok) {
        notify(ok ? tr("Omarchy now uses this town.") : tr("Could not set the town in Omarchy."));
        process->deleteLater();
    };
    connect(process, &QProcess::finished, this, [done](int code, QProcess::ExitStatus status) {
        done(!code && status == QProcess::NormalExit);
    });
    connect(process, &QProcess::errorOccurred, this, [done](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart) done(false);
    });
    QTimer::singleShot(10000, process, &QProcess::kill);
    process->start(m_paths.locationTool, {"--set", m_place["name"].toString(),
        QString::number(m_place["latitude"].toDouble(), 'f', 2) + "," + QString::number(m_place["longitude"].toDouble(), 'f', 2),
        "--country", m_place["country"].toString()});
}

bool Weather::addSite(const QString &name, const QString &address) {
    QUrl url(address, QUrl::StrictMode);
    if (name.trimmed().isEmpty() || !url.isValid() || url.scheme() != "https" || url.host().isEmpty() || !url.userInfo().isEmpty())
        return false;
    m_sites << QVariantMap{{"name", name.trimmed()}, {"url", url.toString(QUrl::FullyEncoded)}};
    saveOptions();
    emit changed();
    return true;
}

void Weather::removeSite(int index) {
    if (index < 0 || index >= m_sites.size()) return;
    m_sites.removeAt(index);
    saveOptions();
    emit changed();
}
