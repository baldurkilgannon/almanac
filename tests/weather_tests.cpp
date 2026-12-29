// Forecasts, their sources, frost and the climate.

#include "support/services.h"

#include "animals/wildlife.h"
#include "weather/weather.h"

#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QTimeZone>

class WeatherTests : public QObject {
    Q_OBJECT

private slots:
    void zonesFollowTheScale() {
        const auto zone = [](double f) { return Weather::zoneOf((f - 32) * 5 / 9 + 1e-9); };
        QCOMPARE(zone(-70), QString("1a"));
        QCOMPARE(zone(-60), QString("1a"));
        QCOMPARE(zone(-55), QString("1b"));
        QCOMPARE(zone(12), QString("8a"));
        QCOMPARE(zone(15), QString("8b"));
        QCOMPARE(zone(20), QString("9a"));
        QCOMPARE(zone(99), QString("13b"));
    }

    void frostDatesNorthSouthAndNone() {
        const auto climate = [](bool south, double cold) {
            QList<double> lows;
            for (QDate d(2016, 1, 1); d.year() < 2026; d = d.addDays(1)) {
                // The last frost moves a day later each year.
                const int shift = d.year() - 2016, day = d.dayOfYear();
                const bool frost = south ? day >= 130 && day <= 240 + shift : day <= 90 + shift || day >= 300;
                lows << (frost ? cold : 10);
            }
            return Weather::climateFrom(QDate(2016, 1, 1), lows, south);
        };
        const QVariantMap north = climate(false, -10), south = climate(true, -2), none = climate(false, 3);
        QCOMPARE(north.value("years").toInt(), 10);
        QCOMPARE(north.value("lastFrost").toInt(), 95);
        QCOMPARE(north.value("lastFrostLate").toInt(), 97);
        QCOMPARE(north.value("firstFrost").toInt(), 300);
        QCOMPARE(north.value("zone").toString(), QString("8a"));
        QCOMPARE(south.value("lastFrost").toInt(), 245);
        QCOMPARE(south.value("firstFrost").toInt(), 130);
        QCOMPARE(none.value("frostYears").toInt(), 0);
        QVERIFY(!none.contains("lastFrost"));
        QVERIFY(Weather::climateFrom(QDate(), {}, false).isEmpty());
    }

    void savedForecastAndTownTime() {
        QTemporaryDir dir;
        FakeWeather service;
        auto paths = service.paths(dir.path());
        const QJsonObject place{{"name", "Testby"}, {"latitude", 1}, {"longitude", 2}};
        QDir().mkpath(QFileInfo(paths.settings).path());
        QDir().mkpath(QFileInfo(paths.cache).path());
        QVERIFY(write(paths.settings, QJsonDocument(place).toJson()));
        auto forecast = QJsonDocument::fromJson(FakeWeather::answer("/forecast")).object();
        forecast["timezone"] = "CET";
        forecast["current"] = QJsonObject{{"time", "2026-03-29T03:00"}, {"temperature_2m", 5}};
        forecast["daily"] = QJsonObject{{"time", QJsonArray{"2026-03-29"}}, {"temperature_2m_min", QJsonArray{1}},
                                        {"temperature_2m_max", QJsonArray{9}}, {"sunrise", QJsonArray{"2026-03-29T06:30"}}};
        forecast["hourly"] = QJsonObject{{"time", QJsonArray{"2026-03-29T01:00", "2026-03-29T02:00", "2026-03-29T03:00"}},
                                         {"temperature_2m", QJsonArray{4, 4, 5}}};
        forecast["utc_offset_seconds"] = 3600;
        for (bool old : {false, true}) {
            if (old)
                forecast.remove("hourly");
            auto cache = place;
            cache["forecast"] = QString::fromUtf8(QJsonDocument(forecast).toJson());
            cache["updated"] = double(QDateTime::currentMSecsSinceEpoch() + (old ? 0 : 86400000));
            cache["climate"] = QJsonObject{{"years", 20}, {"zone", "8a"}, {"warmth", QJsonArray()}};
            QVERIFY(write(paths.cache, QJsonDocument(cache).toJson()));
            Weather weather(paths);
            weather.setForeground(false);
            weather.refresh(true);
            QVERIFY(!weather.busy());
            QCOMPARE(weather.hours().size(), old ? 0 : 2);
            const auto day = weather.days().first().toMap();
            QCOMPARE(weather.dayName(day.value("date").toDouble(), "yyyy-MM-dd"), QString("2026-03-29"));
            QCOMPARE(weather.clock(day.value("sunrise").toDouble()), QLocale().toString(QTime(6, 30), QLocale::ShortFormat).replace(QChar(0x202f), QChar(0xa0)));
            QCOMPARE(weather.updated() == 0, old);
            const auto stamp = [](const QString &iso) { return QDateTime::fromString(iso, Qt::ISODate).toMSecsSinceEpoch(); };
            QCOMPARE(weather.townHour(stamp("2026-03-29T00:30Z")), stamp("2026-03-29T01:00Z"));
            QCOMPARE(weather.townHour(stamp("2026-03-29T01:30Z")), stamp("2026-03-29T03:00Z"));
            QCOMPARE(weather.townHour(stamp("2026-10-25T01:30Z")), stamp("2026-10-25T02:00Z"));
            weather.setForeground(true);
            QTRY_VERIFY(!weather.busy());
            weather.setForeground(true);
            QVERIFY(!weather.busy());
            QCOMPARE(weather.hours().size(), 168);
        }
        QCOMPARE(service.asked.size(), 2);
        QCOMPARE(service.asked.filter("/forecast").size(), 2);
    }

    void secondTownIsAskedForAtOnce() {
        QTemporaryDir dir;
        FakeWeather service;
        Weather weather(service.paths(dir.path()));
        for (int i = 1; i < 3; ++i) {
            weather.choose({{"name", "Testby"}, {"latitude", i}, {"longitude", 2}});
            QTRY_VERIFY(!weather.busy());
            QCOMPARE(weather.days().size(), 7);
            QCOMPARE(service.asked.filter("/forecast").size(), i);
        }
    }

    void weatherSourcesAndKeys() {
        QTemporaryDir dir;
        FakeWeather service;
        const auto paths = service.paths(dir.path());
#ifndef Q_OS_WIN
        // Stands in for the keyring: notes its arguments, and keeps what it is told.
        QVERIFY(write(paths.secretTool, "#!/bin/sh\ncd \"$(dirname \"$0\")\"\necho \"$@\" >> arguments\nif [ \"$1\" = store ]; then cat > kept; else cat kept; fi\n"));
        QFile::setPermissions(paths.secretTool, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
#endif
        {
            Weather weather(paths);
            weather.choose({{"name", "Testby"}, {"country", "US"}, {"latitude", 40}, {"longitude", -75}});
            QTRY_VERIFY(!weather.busy());
            weather.useSource("OpenWeather", "bad-key");
            QTRY_VERIFY(!weather.busy());
            // A failed test changes nothing and doesn't stop the source in use.
            QCOMPARE(weather.source(), QString("Open-Meteo"));
            QVERIFY(weather.problem().isEmpty() && !weather.property("notice").toString().isEmpty());
            QCOMPARE(weather.days().size(), 7);
            // The same key again waits; another may be tried at once.
            const auto sent = service.asked.size();
            weather.useSource("OpenWeather", "bad-key");
            QVERIFY(!weather.busy());
            QCOMPARE(service.asked.size(), sent);

            weather.useSource("OpenWeather", "tell-nobody");
            QTRY_VERIFY(!weather.busy());
            QCOMPARE(weather.source(), QString("OpenWeather"));
            auto day = weather.days().first().toMap(), hour = weather.hours().first().toMap();
            QCOMPARE(day["high"].toDouble(), 5.0);
            QCOMPARE(day["rain"].toDouble(), 1.5);
            QCOMPARE(day["code"].toInt(), 3);
            QCOMPARE(weather.now()["code"].toInt(), 73);
            QCOMPARE(hour["wind"].toDouble(), 36.0);
            QCOMPARE(hour["chance"].toDouble(), 40.0);
            const auto graphed = [&](double rain) {
                const auto first = weather.hours().first().toMap();
                return first["feels"].toDouble() == -1 && first["dew"].toDouble() == 1.5 && qFuzzyCompare(first["cloud"].toDouble(), 80.0)
                    && first["rain"].toDouble() == rain;
            };
            QVERIFY(graphed(0.7));
            QCOMPARE(QDateTime::fromMSecsSinceEpoch(hour["time"].toLongLong(), QTimeZone::UTC).time(), QTime(11, 0));
            QVERIFY(!day.contains("uv"));

            weather.useSource("Pirate Weather", "tell-nobody");
            QTRY_VERIFY(!weather.busy());
            QCOMPARE(weather.source(), QString("Pirate Weather"));
            day = weather.days().first().toMap();
            QCOMPARE(day["rain"].toDouble(), 12.0);
            QCOMPARE(day["code"].toInt(), 73);
            QCOMPARE(weather.hours().first().toMap()["humidity"].toDouble(), 50.0);
            QVERIFY(graphed(0.2));

            weather.setSharing(true);
            const QString shared = paths.state + "/weather.json";
#ifndef Q_OS_WIN
            QCOMPARE(QFile::permissions(shared) & (QFile::ReadGroup | QFile::ReadOther), QFile::Permissions());
#endif
            QCOMPARE(readCatalog(shared)["source"].toString(), QString("Pirate Weather"));
        }
        // The next start gets the key from the keyring; it is in no other file.
        {
            Weather again(paths);
            QTRY_VERIFY(!again.busy());
            const auto before = service.asked.size();
            again.refresh(true);
            QTRY_VERIFY(!again.busy());
            QCOMPARE(service.asked.size(), before + 1);
            QVERIFY(service.asked.last().contains("/pirate/tell-nobody/40.00,-75.00"));
        }
        QDirIterator files(dir.path(), QDir::Files | QDir::Hidden, QDirIterator::Subdirectories);
        int holding = 0;
        while (files.hasNext()) {
            QFile file(files.next());
            QVERIFY(file.open(QIODevice::ReadOnly));
            holding += file.readAll().contains("tell-nobody");
        }
#ifdef Q_OS_WIN
        QCOMPARE(holding, 0);
#else
        QCOMPARE(holding, 1);
#endif

        // A keyed source stops at a hundred a day, also after a restart.
        auto counts = readCatalog(paths.state + "/requests.json");
        auto entry = counts["Pirate Weather"].toObject();
        QCOMPARE(entry["calls"].toInt(), 2);
        entry["calls"] = 100;
        counts["Pirate Weather"] = entry;
        QVERIFY(write(paths.state + "/requests.json", QJsonDocument(counts).toJson()));
        Weather capped(paths);
        QTRY_VERIFY(!capped.busy());
        const auto before = service.asked.size();
        capped.refresh(true);
        QVERIFY(!capped.busy());
        QCOMPARE(service.asked.size(), before);

        capped.useSource("NWS");
        QTRY_VERIFY(!capped.busy());
        QCOMPARE(capped.source(), QString("NWS"));
#ifdef Q_OS_WIN
        PCREDENTIALW credential = nullptr;
        QVERIFY(!CredReadW((service.prefix + "Pirate Weather").toStdWString().c_str(), CRED_TYPE_GENERIC, 0, &credential));
        QCOMPARE(GetLastError(), DWORD(ERROR_NOT_FOUND));
#endif
        QCOMPARE(capped.days().first().toMap()["high"].toDouble(), 10.0);
        QCOMPARE(capped.days().first().toMap()["low"].toDouble(), 0.0);
        QCOMPARE(capped.now()["windFrom"].toDouble(), 180.0);
        QCOMPARE(capped.hours().first().toMap()["dew"].toDouble(), 2.5);
        // Outside the US it hands over to Open-Meteo rather than leaving no weather.
        capped.choose({{"name", "Testby"}, {"country", "DK"}, {"latitude", 55}, {"longitude", 11}});
        QTRY_VERIFY(!capped.busy());
        QCOMPARE(capped.source(), QString("Open-Meteo"));
        QCOMPARE(capped.days().size(), 7);
    }

    void limitsHoldForTestsToo() {
        QTemporaryDir dir;
        FakeWeather service;
        Weather weather(service.paths(dir.path()));
        weather.choose({{"name", "Testby"}, {"latitude", 55}, {"longitude", 11}});
        QTRY_VERIFY(!weather.busy());
        // The forecast in use is told to wait: testing the same source waits as well.
        service.status = "429 Too Many Requests\r\nRetry-After: 900";
        weather.refresh(true);
        QTRY_VERIFY(!weather.busy());
        const auto sent = service.asked.size();
        weather.useSource("Open-Meteo");
        QVERIFY(!weather.busy());
        QCOMPARE(service.asked.size(), sent);
        // Another source isn't held up by it, and going on with it isn't either.
        service.status = "200 OK";
        weather.useSource("Pirate Weather", "three");
        QTRY_COMPARE(weather.source(), QString("Pirate Weather"));
        QTRY_VERIFY(!weather.busy());
        const auto then = service.asked.size();
        weather.refresh(true);
        QTRY_VERIFY(service.asked.size() > then);
        QTRY_VERIFY(!weather.busy());
        // Back to the first, which still has to wait.
        const auto last = service.asked.size();
        weather.useSource("Open-Meteo");
        QVERIFY(!weather.busy());
        QCOMPARE(service.asked.size(), last);
    }

    void waitOfATestOutlastsASwitch() {
        QTemporaryDir dir;
        FakeWeather service;
        Weather weather(service.paths(dir.path()));
        weather.choose({{"name", "Testby"}, {"latitude", 55}, {"longitude", 11}});
        QTRY_VERIFY(!weather.busy());
        service.status = "429 Too Many Requests\r\nRetry-After: 900";
        weather.useSource("Open-Meteo");
        QTRY_VERIFY(!weather.busy());
        service.status = "200 OK";
        weather.useSource("Pirate Weather", "three");
        QTRY_COMPARE(weather.source(), QString("Pirate Weather"));
        QTRY_VERIFY(!weather.busy());
        const auto sent = service.asked.size();
        weather.useSource("Open-Meteo");
        QVERIFY(!weather.busy());
        QCOMPARE(service.asked.size(), sent);
    }

    void midnightMovesTheDaysOn() {
        QTemporaryDir dir;
        FakeWeather service;
        const auto paths = service.paths(dir.path());
        QDir().mkpath(QFileInfo(paths.settings).path());
        QDir().mkpath(QFileInfo(paths.cache).path());
        QVERIFY(write(paths.settings, R"({"name":"Testby","latitude":1,"longitude":2,"zone":"Asia/Tokyo"})"));
        const auto now = QDateTime::currentDateTimeUtc();
        const QDate today = now.toTimeZone(QTimeZone("Asia/Tokyo")).date();
        const auto days = [&](int from, int to, double rain) {
            QJsonArray list;
            for (int i = from; i <= to; ++i)
                list << QJsonObject{{"date", double(today.addDays(i).startOfDay(QTimeZone::UTC).toMSecsSinceEpoch())}, {"high", 20}, {"rain", rain}};
            return list;
        };
        const auto cache = [&](int from, int to) {
            return QJsonDocument(QJsonObject{{"latitude", 1}, {"longitude", 2}, {"zone", "Asia/Tokyo"}, {"source", "Open-Meteo"}, {"updated", double(now.toMSecsSinceEpoch())}, {"before", 7},
                {"days", days(from, to, 5)}, {"past", days(from - 7, from - 1, 1)}, {"hours", QJsonArray{QJsonObject{{"time", 1}}}}, {"climate", QJsonObject{{"years", 20}, {"zone", "8a"}, {"warmth", QJsonArray()}}}}).toJson();
        };
        QVERIFY(write(paths.cache, cache(-1, 5)));
        Weather weather(paths);
        QCOMPARE(weather.days().size(), 7);
        weather.setForeground(true);
        QCOMPARE(weather.days().size(), 6);
        QCOMPARE(weather.days().first().toMap()["date"].toDouble(), double(today.startOfDay(QTimeZone::UTC).toMSecsSinceEpoch()));
        QCOMPARE(weather.past().size(), 7);
        QCOMPARE(weather.rainBefore(), 11.0);
        // A source that tells of no past: yesterday is remembered, over a refresh too.
        auto bare = QJsonDocument::fromJson(cache(-1, 5)).object();
        bare["past"] = QJsonArray();
        QVERIFY(write(paths.cache, QJsonDocument(bare).toJson()));
        Weather short_(paths);
        short_.setForeground(true);
        QCOMPARE(short_.past().size(), 1);
        QCOMPARE(short_.past()[0].toMap()["rain"].toDouble(), 5.0);
        QVERIFY(std::isnan(short_.rainBefore()));
        short_.useSource("Pirate Weather", "key");
        QTRY_COMPARE(short_.source(), QString("Pirate Weather"));
        QCOMPARE(short_.past().size(), 1);
        QCOMPARE(short_.past()[0].toMap()["rain"].toDouble(), 5.0);
        QFile::remove(paths.settings + ".options");
        // One that has run out stays, with its age.
        QVERIFY(write(paths.cache, cache(-9, -3)));
        Weather old(paths);
        old.setForeground(true);
        QCOMPARE(old.days().size(), 7);
        // The town's clock is known before any forecast is.
        QFile::remove(paths.cache);
        Weather fresh(paths);
        QVERIFY(fresh.zoned());
        QCOMPARE(fresh.wall(0), 9 * 3600000.0);
        QCOMPARE(fresh.townHour(0), 9 * 3600000.0);
        QVERIFY(write(paths.settings, R"({"name":"Testby","latitude":1,"longitude":2,"zone":"Moon/Base"})"));
        QVERIFY(!Weather(paths).zoned());
    }

    void limitedSourceWaits() {
        QTemporaryDir dir;
        FakeWeather service;
        Weather weather(service.paths(dir.path()));
        weather.choose({{"name", "Testby"}, {"latitude", 55}, {"longitude", 11}});
        QTRY_VERIFY(!weather.busy());
        service.status = "429 Too Many Requests\r\nRetry-After: 900";
        weather.useSource("OpenWeather", "one");
        QTRY_VERIFY(!weather.busy());
        const auto sent = service.asked.size();
        weather.useSource("OpenWeather", "two");
        QVERIFY(!weather.busy());
        QCOMPARE(service.asked.size(), sent);
        service.status = "200 OK";
        weather.useSource("Pirate Weather", "three");
        QTRY_COMPARE(weather.source(), QString("Pirate Weather"));
    }

    void badArchiveKeepsForecast() {
        QTemporaryDir dir;
        FakeWeather service;
        auto paths = service.paths(dir.path());
        paths.archiveUrl = paths.searchUrl; // Valid JSON without any lows.
        Weather weather(paths);
        weather.choose({{"name", "Testby"}, {"latitude", 1}, {"longitude", 2}});
        QTRY_VERIFY(!weather.busy());
        QVERIFY(!weather.problem().isEmpty());
        QCOMPARE(weather.days().size(), 7);
        QVERIFY(weather.climate().isEmpty());
        for (int i = 0; i < 20; ++i) {
            weather.setForeground(false);
            weather.setForeground(true);
            weather.refresh(true);
            QVERIFY(!weather.busy());
        }
        QCOMPARE(service.asked.size(), 2);
    }

    void failedRequestsWait() {
        QTemporaryDir dir;
        FakeWeather service;
        service.broken = true;
        Weather weather(service.paths(dir.path()));
        weather.choose({{"name", "Testby"}, {"latitude", 1}, {"longitude", 2}});
        Wildlife wildlife(&weather, service.wildPaths(dir.path()));
        wildlife.setOn(true);
        for (int i = 0; i < 20; ++i) {
            QTRY_VERIFY(!weather.busy() && !wildlife.busy());
            weather.refresh();
            wildlife.refresh();
        }
        QTRY_VERIFY(!weather.busy() && !wildlife.busy());
        QCOMPARE(service.asked.filter("/forecast").size(), 1);
        QCOMPARE(service.asked.filter("/archive").size(), 1);
        QCOMPARE(service.asked.filter("/wild").size(), 1);
        QVERIFY(!wildlife.problem().isEmpty());
        QVERIFY(!QFile::exists(service.wildPaths(dir.path()).cache));
        QCOMPARE(service.asked.size(), 3);
    }

    void weatherAsksOnlyOnceATownIsPicked() {
        QTemporaryDir dir;
        FakeWeather service;
        {
            Weather weather(service.paths(dir.path()));
            weather.refresh(true);
            QTest::qWait(100);
            QVERIFY(service.asked.isEmpty());

            weather.search("Test by&x=1");
            QTRY_COMPARE(weather.found().size(), 2);
            QVERIFY2(service.asked.first().contains("Test%20by%26x%3D1"), qPrintable(service.asked.first()));
            weather.choose(weather.found().first().toMap());
            QTRY_VERIFY(!weather.climate().isEmpty() && !weather.days().isEmpty());
            QCOMPARE(weather.days().size(), 7);
            QCOMPARE(weather.rainBefore(), 14.0);
            // Hours from the start of today; what the answer lacks is left out.
            QCOMPARE(weather.hours().size(), 7 * 24);
            QCOMPARE(weather.hours().first().toMap().value("time").toDouble(), weather.days().first().toMap().value("date").toDouble());
            QVERIFY(!weather.hours().first().toMap().value("light").toBool());
            QCOMPARE(weather.days().first().toMap().value("humidity").toDouble(), 70.0);
            QVERIFY(!weather.days().first().toMap().contains("uv"));
            QCOMPARE(weather.climate().value("lastFrost").toInt(), 100);
            QVERIFY(!weather.imperial());
            // Rounded before it is sent.
            QVERIFY(service.asked.last().contains("latitude=55.12&longitude=10.99"));
        }
        // The next start reads what was kept and asks for nothing.
        const int before = service.asked.size();
        Weather again(service.paths(dir.path()));
        again.setForeground(true);
        QCOMPARE(again.place().value("name").toString(), QString("Testby"));
        QCOMPARE(again.days().size(), 7);
        QCOMPARE(again.climate().value("lastFrost").toInt(), 100);
        QTest::qWait(100);
        QCOMPARE(service.asked.size(), before);

        // A bad answer is said, and what was held stays.
        service.broken = true;
        again.refresh(true);
        QTRY_VERIFY(!again.problem().isEmpty());
        QCOMPARE(again.days().size(), 7);
        again.forget();
        QVERIFY(again.days().isEmpty());
        QVERIFY(!QFile::exists(dir.path() + "/config/place.json"));
        QVERIFY(!QFile::exists(dir.path() + "/cache/weather.json"));
    }

    void monthsOfTheYearAreAveraged() {
        QList<double> days;
        for (QDate d(2023, 1, 1); d.year() < 2025; d = d.addDays(1))
            days << (d.month() == 2 ? qQNaN() : d.month());
        QVERIFY(Weather::monthly(QDate(2023, 1, 1), days, 1).isEmpty());
        for (double &day : days)
            day = std::isnan(day) ? 2 : day;
        const QVariantList months = Weather::monthly(QDate(2023, 1, 1), days, 10);
        QCOMPARE(months.size(), 12);
        QCOMPARE(months[1].toDouble(), 20.0);
        QCOMPARE(months[11].toDouble(), 120.0);
        QVERIFY(Weather::monthly(QDate(), days, 1).isEmpty());
    }
};

ALMANAC_PART("weather", WeatherTests)
#include "weather_tests.moc"
