#include "weather/providers.h"

#include <QDateTime>
#include <QJsonArray>
#include <QRegularExpression>
#include <cmath>

static constexpr double missing = std::numeric_limits<double>::quiet_NaN();

static void copy(QVariantMap &to, const QString &name, QJsonValue value, double factor = 1) {
    if (value.isDouble())
        to[name] = value.toDouble() * factor;
}

static bool meteo(const QJsonObject &root, Forecast &out) {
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
    if (!today.isValid())
        return false;
    const auto zoneId = root.value("timezone").toString().toUtf8();
    const auto zone = zoneId.isEmpty() ? QTimeZone() : QTimeZone(zoneId);
    // The hours first; each day's humidity is the mean of its own.
    const QJsonObject hourly = root.value("hourly").toObject();
    const QJsonArray times = hourly.value("time").toArray();
    const auto hourNumber = [&](const char *key, int i) {
        const QJsonValue value = hourly.value(key).toArray().at(i);
        return value.isDouble() ? value.toDouble() : missing;
    };
    QVariantList hours;
    QHash<QDate, QPair<double, int>> humid;
    for (int i = 0; i < times.size() && i < 1500; ++i) {
        const QDateTime time = QDateTime::fromString(times.at(i).toString() + "Z", Qt::ISODate);
        const double temperature = hourNumber("temperature_2m", i), code = hourNumber("weather_code", i);
        if (!time.isValid() || time.date() < today || std::isnan(temperature))
            continue;
        // Some forecasts still list the hour skipped in spring.
        if (zone.isValid()) {
            const QDateTime local(time.date(), time.time(), zone);
            if (!local.isValid() || local.time() != time.time() || local.date() != time.date())
                continue;
        }
        const double chance = hourNumber("precipitation_probability", i), humidity = hourNumber("relative_humidity_2m", i);
        if (!std::isnan(humidity)) {
            humid[time.date()].first += humidity;
            ++humid[time.date()].second;
        }
        QVariantMap hour{{"time", double(time.toMSecsSinceEpoch())}, {"temperature", temperature}};
        if (std::isfinite(code)) hour["code"] = int(code);
        if (std::isfinite(chance)) hour["chance"] = chance;
        if (const auto light = hourNumber("is_day", i); std::isfinite(light)) hour["light"] = light != 0;
        for (const auto &[name, key] : {std::pair("wind", "wind_speed_10m"), std::pair("windFrom", "wind_direction_10m"), std::pair("pressure", "pressure_msl"), std::pair("snow", "snow_depth"),
                                        std::pair("humidity", "relative_humidity_2m"), std::pair("feels", "apparent_temperature"), std::pair("dew", "dew_point_2m"),
                                        std::pair("cloud", "cloud_cover"), std::pair("rain", "precipitation"), std::pair("gusts", "wind_gusts_10m")})
            if (const double value = hourNumber(key, i); std::isfinite(value)) hour[name] = value;
        hours << hour;
    }
    QVariantList days, gone;
    double before = 0;
    int past = 0;
    for (int i = 0; i < dates.size(); ++i) {
        const QDate date = QDate::fromString(dates.at(i).toString(), Qt::ISODate);
        const double rain = number("precipitation_sum", i), high = number("temperature_2m_max", i), low = number("temperature_2m_min", i);
        if (!date.isValid())
            continue;
        if (date < today) {
            if (std::isfinite(rain) && date.daysTo(today) <= 7) {
                before += rain;
                ++past;
                QVariantMap day{{"date", double(date.startOfDay(QTimeZone::UTC).toMSecsSinceEpoch())}, {"rain", rain}};
                if (std::isfinite(high)) day["high"] = high;
                gone << day;
            }
            continue;
        }
        const double chance = number("precipitation_probability_max", i), code = number("weather_code", i);
        QVariantMap day{{"date", double(date.startOfDay(QTimeZone::UTC).toMSecsSinceEpoch())}};
        if (std::isfinite(high)) day["high"] = high;
        if (std::isfinite(low)) day["low"] = low;
        if (std::isfinite(rain)) day["rain"] = rain;
        if (std::isfinite(code)) day["code"] = int(code);
        if (std::isfinite(chance)) day["chance"] = chance;
        for (const auto &[name, key] : {std::pair("feelsHigh", "apparent_temperature_max"), std::pair("feelsLow", "apparent_temperature_min"),
                                        std::pair("wind", "wind_speed_10m_max"), std::pair("windFrom", "wind_direction_10m_dominant"),
                                        std::pair("gusts", "wind_gusts_10m_max"), std::pair("uv", "uv_index_max")})
            if (const double value = number(key, i); !std::isnan(value))
                day[name] = value;
        for (const char *key : {"sunrise", "sunset"})
            if (const QDateTime time = QDateTime::fromString(daily.value(key).toArray().at(i).toString() + "Z", Qt::ISODate); time.isValid())
                day[key] = double(time.toMSecsSinceEpoch());
        if (const auto mean = humid.value(date); mean.second)
            day["humidity"] = mean.first / mean.second;
        days << day;
    }
    if (days.isEmpty())
        return false;
    out.zone = zone;
    out.days = days;
    out.hours = hours;
    out.past = gone;
    if (past == 7) out.rainBefore = before;
    copy(out.now, "temperature", current["temperature_2m"]);
    copy(out.now, "code", current["weather_code"]);
    copy(out.now, "offset", root["utc_offset_seconds"]);
    if (current["is_day"].isDouble()) out.now["light"] = current["is_day"].toInt() != 0;
    return true;
}

static int condition(int id) {
    if (id >= 200 && id <= 232) return 95;
    if (id >= 300 && id <= 321) return 53;
    if (id == 511) return 66;
    if (id >= 500 && id <= 504) return id == 500 ? 61 : id == 501 ? 63 : 65;
    if (id >= 520 && id <= 531) return id == 520 ? 80 : id == 522 ? 82 : 81;
    if (id >= 600 && id <= 622) return id == 600 ? 71 : id == 602 ? 75 : id >= 620 ? 85 : 73;
    if (id == 701 || id == 741) return 45;
    if (id >= 800 && id <= 804) return qMin(3, id - 800);
    return -1;
}

static int description(QString text) {
    text = text.toLower().replace('-', ' ');
    if (text.contains("thunder")) return 95;
    if (text.contains("freezing rain")) return 66;
    if (text.contains("snow") || text.contains("sleet")) return 73;
    if (text.contains("shower")) return 81;
    if (text.contains("drizzle")) return 53;
    if (text.contains("rain")) return 63;
    if (text.contains("fog")) return 45;
    if (text.contains("partly") || text.contains("mostly cloudy")) return 2;
    if (text.contains("mostly")) return 1;
    if (text.contains("cloudy")) return 3;
    if (text.contains("clear") || text.contains("sunny")) return 0;
    return -1;
}

template<bool pirate>
static bool oneCall(const QJsonObject &root, Forecast &out) {
    const auto offset = root[pirate ? "offset" : "timezone_offset"];
    out.zone = QTimeZone(root["timezone"].toString().toUtf8());
    if (!out.zone.isValid() && offset.isDouble())
        out.zone = QTimeZone::fromSecondsAheadOfUtc(qRound(offset.toDouble() * (pirate ? 3600 : 1)));
    if (!out.zone.isValid()) return false;
    auto local = [&](QJsonValue epoch) {
        return QDateTime::fromSecsSinceEpoch(epoch.toInteger(), out.zone);
    };
    auto wall = [](const QDateTime &t) {
        return double(QDateTime(t.date(), t.time(), QTimeZone::UTC).toMSecsSinceEpoch());
    };
    auto fields = [](const QJsonObject &row) {
        QVariantMap values;
        const auto icon = row["icon"].toString();
        int code = pirate ? description(icon) : condition(row["weather"].toArray().at(0).toObject()["id"].toInt());
        if (code >= 0) values["code"] = code;
        copy(values, "temperature", row[pirate ? "temperature" : "temp"]);
        copy(values, "chance", row[pirate ? "precipProbability" : "pop"], 100);
        copy(values, "wind", row[pirate ? "windSpeed" : "wind_speed"], 3.6);
        copy(values, "gusts", row[pirate ? "windGust" : "wind_gust"], 3.6);
        copy(values, "windFrom", row[pirate ? "windBearing" : "wind_deg"]);
        copy(values, "humidity", row["humidity"], pirate ? 100 : 1);
        copy(values, "uv", row[pirate ? "uvIndex" : "uvi"]);
        copy(values, "pressure", row["pressure"]);
        copy(values, "feels", row[pirate ? "apparentTemperature" : "feels_like"]);
        copy(values, "dew", row[pirate ? "dewPoint" : "dew_point"]);
        copy(values, "cloud", row[pirate ? "cloudCover" : "clouds"], pirate ? 100 : 1);
        if (pirate) {
            copy(values, "rain", row["precipIntensity"]);
            if (icon.endsWith("-night") || icon.endsWith("-day")) values["light"] = icon.endsWith("-day");
        } else {
            copy(values, "rain", row["rain"].toObject()["1h"]);
            const auto sky = row["weather"].toArray().at(0).toObject()["icon"].toString();
            if (sky.endsWith('d') || sky.endsWith('n')) values["light"] = sky.endsWith('d');
        }
        return values;
    };
    const auto current = root[pirate ? "currently" : "current"].toObject();
    out.now = fields(current);
    const auto stamp = pirate ? "time" : "dt";
    if (current[stamp].isDouble()) out.now["offset"] = local(current[stamp]).offsetFromUtc();
    for (bool daily : {false, true}) {
        const auto block = root[daily ? "daily" : "hourly"];
        const auto rows = pirate ? block.toObject()["data"].toArray() : block.toArray();
        for (const auto &value : rows) {
            const auto row = value.toObject();
            if (!row[stamp].isDouble()) continue;
            auto data = fields(row);
            const auto time = local(row[stamp]);
            if (!daily) {
                if (!data.contains("temperature")) continue;
                // OpenWeather leaves out the rain and snow of a dry hour.
                if (!pirate) data["rain"] = row["rain"].toObject()["1h"].toDouble() + row["snow"].toObject()["1h"].toDouble();
                data["time"] = wall(time);
                out.hours << data;
                continue;
            }
            data["date"] = double(time.date().startOfDay(QTimeZone::UTC).toMSecsSinceEpoch());
            const auto temp = pirate ? row : row["temp"].toObject();
            copy(data, "high", temp[pirate ? "temperatureMax" : "max"]);
            copy(data, "low", temp[pirate ? "temperatureMin" : "min"]);
            if (pirate) {
                // Daily intensity is the mean rate over the local day.
                const auto date = time.date();
                copy(data, "rain", row["precipIntensity"], date.startOfDay(out.zone).secsTo(date.addDays(1).startOfDay(out.zone)) / 3600.);
                copy(data, "feelsHigh", row["apparentTemperatureMax"]);
                copy(data, "feelsLow", row["apparentTemperatureMin"]);
            } else {
                copy(data, "rain", row["rain"]);
            }
            for (QString key : {"sunrise", "sunset"}) {
                const auto epoch = row[pirate ? key + "Time" : key];
                if (epoch.isDouble()) data[key] = wall(local(epoch));
            }
            out.days << data;
        }
    }
    return !out.days.isEmpty() && !out.hours.isEmpty() && out.now.contains("temperature");
}

static bool national(const QJsonObject &root, Forecast &out) {
    out.zone = QTimeZone(root["timeZone"].toString().toUtf8());
    QMap<QDate, QVariantMap> days;
    const QStringList compass = QString("N NNE NE ENE E ESE SE SSE S SSW SW WSW W WNW NW NNW").split(' ');
    static const QRegularExpression speed(R"((\d+) (mph|km/h)$)");
    for (bool daily : {false, true}) {
        const auto periods = root[daily ? "forecast" : "forecastHourly"].toArray();
        for (const auto &value : periods) {
            const auto row = value.toObject();
            auto time = QDateTime::fromString(row["startTime"].toString(), Qt::ISODate);
            if (!time.isValid() || !row["temperature"].isDouble()) continue;
            const auto unit = row["temperatureUnit"].toString();
            if (unit != "F" && unit != "C") continue;
            double temp = row["temperature"].toDouble();
            if (unit == "F") temp = (temp - 32) / 1.8;
            QVariantMap data;
            if (const int code = description(row["shortForecast"].toString()); code >= 0) data["code"] = code;
            copy(data, "chance", row["probabilityOfPrecipitation"].toObject()["value"]);
            copy(data, "humidity", row["relativeHumidity"].toObject()["value"]);
            const auto wind = speed.match(row["windSpeed"].toString());
            if (wind.hasMatch()) data["wind"] = wind.captured(1).toDouble() * (wind.captured(2) == "mph" ? 1.609344 : 1);
            const int direction = compass.indexOf(row["windDirection"].toString());
            if (direction >= 0) data["windFrom"] = direction * 22.5;
            if (daily) {
                if (!row["isDaytime"].isBool()) continue;
                const bool light = row["isDaytime"].toBool();
                auto &day = days[time.date()];
                if (light || day.isEmpty()) day.insert(data);
                day["date"] = double(time.date().startOfDay(QTimeZone::UTC).toMSecsSinceEpoch());
                day[light ? "high" : "low"] = temp;
            } else {
                data["temperature"] = temp;
                const auto dew = row["dewpoint"].toObject();
                copy(data, "dew", dew["value"]);
                if (dew["unitCode"].toString().endsWith("degF") && data.contains("dew")) data["dew"] = (data["dew"].toDouble() - 32) / 1.8;
                if (row["isDaytime"].isBool()) data["light"] = row["isDaytime"].toBool();
                if (out.hours.isEmpty()) {
                    out.now = data;
                    out.now["offset"] = time.offsetFromUtc();
                }
                data["time"] = double(QDateTime(time.date(), time.time(), QTimeZone::UTC).toMSecsSinceEpoch());
                out.hours << data;
            }
        }
    }
    for (const auto &day : days) out.days << day;
    return !days.isEmpty() && !out.hours.isEmpty();
}

const Provider *Provider::find(const QString &name) {
    static const Provider providers[] = {
        {"Open-Meteo", "https://api.open-meteo.com/v1/forecast", 300, meteo},
        {"OpenWeather", "https://api.openweathermap.org/data/3.0/onecall", 900, oneCall<false>},
        {"Pirate Weather", "https://api.pirateweather.net/forecast/", 900, oneCall<true>},
        {"NWS", "https://api.weather.gov/points/", 600, national}
    };
    for (const auto &provider : providers)
        if (provider.name == name) return &provider;
    return nullptr;
}
