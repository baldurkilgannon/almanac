// Fishing and hunting: tides, seasons and the light of the day.

#include "support/services.h"

#include "astrology/charts.h"
#include "outdoors/outdoors.h"
#include "outdoors/tides.h"
#include "weather/weather.h"

#include <QDir>
#include <QFile>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTimeZone>

#include <memory>

class OutdoorsTests : public QObject {
    Q_OBJECT

private slots:
    void windowsKeepEachOthersChanges() {
        QTemporaryDir dir;
        const Outdoors::Paths paths{dir.path() + "/seasons.json", "true", dir.path() + "/reminders"};
        Outdoors one(paths), two(paths);
        QCOMPARE(one.add("Deer", "2026-10-01", "2026-11-01", false), QString());
        QCOMPARE(two.add("Trout", "2026-04-01", "2026-09-30", true), QString());
        one.setLate(false);
        QCOMPARE(one.seasons().size(), 2);
        one.remove(0);
        Outdoors again(paths);
        QCOMPARE(again.seasons().size(), 1);
        QCOMPARE(again.seasons()[0].toMap()["name"].toString(), QString("Deer"));
        QVERIFY(!again.late());
        // A damaged file, or nowhere to write: it says so and shows nothing that isn't kept.
        QVERIFY(write(paths.file, "{\"seasons\": ["));
        QCOMPARE(one.add("Elk", "2026-10-01", "2026-11-01", false), QString("save"));
        QCOMPARE(one.seasons().size(), 1);
        QFile file(paths.file);
        QVERIFY(file.open(QIODevice::ReadOnly));
        QCOMPARE(file.readAll(), QByteArray("{\"seasons\": ["));
        QVERIFY(write(dir.path() + "/flat", "x"));
        Outdoors nowhere({dir.path() + "/flat/seasons.json", "true", {}});
        QCOMPARE(nowhere.add("Elk", "2026-10-01", "2026-11-01", false), QString("save"));
        QVERIFY(nowhere.seasons().isEmpty());

        const Charts::Paths people{dir.path() + "/birth.json", dir.path() + "/people.json", dir.path()};
        const QVariantMap place{{"name", "Testby"}, {"latitude", 55.0}, {"longitude", 11.0}, {"zone", "Europe/Copenhagen"}};
        const auto person = [&](const char *name) { return QVariantMap{{"id", ""}, {"name", name}, {"date", "1990-05-01"}, {"time", ""}, {"place", place}}; };
        Charts here(people), there(people);
        QVERIFY(!here.save(person("Anna")).contains("problem"));
        QVERIFY(!there.save(person("Bo")).contains("problem"));
        QCOMPARE(there.people().size(), 2);
        const QByteArray damaged = "{\"people\": [{";
        QVERIFY(write(people.people, damaged));
        QCOMPARE(here.save(person("Cleo"))["problem"].toString(), QString("broken"));
        QVERIFY(!here.remove("x"));
        QFile kept(people.people);
        QVERIFY(kept.open(QIODevice::ReadOnly));
        QCOMPARE(kept.readAll(), damaged);
    }

    void tidesAskOnlyWhenOnAndInView() {
        QTemporaryDir dir;
        FakeWeather service;
        Weather weather(service.paths(dir.path()));
        weather.choose({{"name", "Testby"}, {"country", "US"}, {"latitude", 38.8894}, {"longitude", -77.0352}});
        QTRY_VERIFY(!weather.busy());
        {
            Tides tides(&weather, service.tidePaths(dir.path()));
            tides.view(true);
            QTest::qWait(50);
            QVERIFY(service.asked.filter("/noaa").isEmpty() && tides.station().isEmpty());
            tides.setOn(true);
            QCOMPARE(tides.source(), QString("NOAA"));
            QCOMPARE(tides.station()["id"].toString(), QString("8594900"));
            QTRY_VERIFY(!tides.tides().isEmpty());
            // The station's number goes out, not where the town is.
            QCOMPARE(service.asked.filter("/noaa").size(), 1);
            QVERIFY(service.asked.last().contains("station=8594900") && !service.asked.last().contains("38.") && !service.asked.last().contains("77."));
            tides.refresh();
            QVERIFY(!tides.busy());
        }
        {
            // Kept for next time, and for that station only.
            Tides tides(&weather, service.tidePaths(dir.path()));
            QCOMPARE(tides.tides().size(), 40);
            tides.view(true);
            QVERIFY(!tides.busy());
            tides.search("san fran");
            QVERIFY(!tides.found().isEmpty());
            service.broken = true;
            tides.pick(tides.found().first().toMap()["id"].toString());
            QVERIFY(tides.tides().isEmpty() && tides.picked());
            QTRY_VERIFY(tides.failed());
            tides.refresh();
            QVERIFY(!tides.busy());
            service.broken = false;
            tides.pick({});
            QCOMPARE(tides.station()["id"].toString(), QString("8594900"));
            QTRY_VERIFY(!tides.tides().isEmpty());
            // Out of view, a new town isn't asked about.
            tides.view(false);
            const auto before = service.asked.filter("/marine").size();
            weather.choose({{"name", "Coast"}, {"country", "DK"}, {"latitude", 55.1234}, {"longitude", 10.9876}});
            QCOMPARE(tides.source(), QString("Open-Meteo"));
            QTest::qWait(50);
            QCOMPARE(service.asked.filter("/marine").size(), before);
            tides.view(true);
            QTRY_VERIFY(!tides.tides().isEmpty());
            QVERIFY(service.asked.filter("/marine").last().contains("latitude=55.12&longitude=10.99"));
            QVERIFY(!tides.inland());
            weather.choose({{"name", "Dry"}, {"country", "XX"}, {"latitude", 1}, {"longitude", 25}});
            QTRY_VERIFY(tides.inland());
            QVERIFY(!tides.failed());
            tides.setOn(false);
            QVERIFY(tides.source().isEmpty() && !QFile::exists(dir.path() + "/cache/tides.json"));
        }
    }

    void tidesAreReadRight() {
        const auto list = Tides::predictions(R"({"predictions":[{"t":"2026-12-28 03:58","v":"-0.1","type":"L"},{"t":"2026-12-28 10:02","v":"0.9","type":"H"},{"t":"bad","v":"1","type":"H"},{"t":"2026-12-28 12:00","v":"x","type":"H"}]})");
        QCOMPARE(list.size(), 2);
        QCOMPARE(list[0].toMap()["time"].toDouble(), double(QDateTime(QDate(2026, 12, 28), QTime(3, 58), QTimeZone::UTC).toMSecsSinceEpoch()));
        QVERIFY(!list[0].toMap()["high"].toBool() && list[1].toMap()["high"].toBool());
        QVERIFY(Tides::predictions(R"({"error":{"message":"No data"}})").isEmpty());
        // A twelve hour wave whose top falls between two hours.
        QStringList times, levels;
        for (int i = 0; i < 24; ++i) {
            times << QString("\"2026-12-28T%1:00\"").arg(i, 2, 10, QChar('0'));
            levels << QString::number(2 * std::sin((i - 0.4) * M_PI / 6), 'f', 5);
        }
        bool sea = false;
        const auto turns = Tides::turns(("{\"hourly\":{\"time\":[" + times.join(',') + "],\"sea_level_height_msl\":[" + levels.join(',') + "]}}").toUtf8(), &sea);
        QVERIFY(sea);
        QCOMPARE(turns.size(), 4);
        const double start = QDateTime(QDate(2026, 12, 28), QTime(0, 0), QTimeZone::UTC).toMSecsSinceEpoch();
        QVERIFY(turns[0].toMap()["high"].toBool() && !turns[1].toMap()["high"].toBool());
        QVERIFY(qAbs(turns[0].toMap()["time"].toDouble() - start - 3.4 * 3600000) < 120000);
        QVERIFY(qAbs(turns[0].toMap()["height"].toDouble() - 2) < 0.01);
        QVERIFY(Tides::turns("<html>", &sea).isEmpty() && sea);
        QVERIFY(Tides::turns(R"({"hourly":{"time":["2026-12-28T00:00"],"sea_level_height_msl":[null]}})", &sea).isEmpty() && !sea);
    }

    void seasonsAndReminders() {
        QTemporaryDir dir;
        const Outdoors::Paths paths{dir.path() + "/config/seasons.json", dir.path() + "/timer", dir.path() + "/reminders"};
        {
            Outdoors outdoors(paths);
            QVERIFY(outdoors.late());
            QVERIFY(outdoors.add("", "2027-01-01", "2027-02-01", false) == "wrong" && outdoors.add("Deer", "2027-02-01", "2027-01-01", false) == "wrong");
            QVERIFY(outdoors.add("Deer", "2027-02-30", "2027-03-01", false) == "wrong" && outdoors.add("Deer", "2027-01-01", "2029-01-01", false) == "wrong");
            QVERIFY(outdoors.add("Deer, bow", "2026-10-01", "2027-01-15", false).isEmpty() && outdoors.add("Trout", "2026-04-01", "2026-09-30", true).isEmpty());
            outdoors.setLate(false);
            QCOMPARE(outdoors.days("2026-12-28", "2027-01-15"), 18);
            QCOMPARE(outdoors.days("2026-12-28", "2026-12-28"), 0);
        }
        Outdoors outdoors(paths);
        QVERIFY(!outdoors.late());
        QCOMPARE(outdoors.seasons().size(), 2);
        QCOMPARE(outdoors.seasons()[0].toMap()["name"].toString(), QString("Trout"));
        QVERIFY(outdoors.seasons()[0].toMap()["fishing"].toBool());
        outdoors.remove(5);
        outdoors.remove(0);
        QCOMPARE(outdoors.seasons().size(), 1);

#ifndef Q_OS_WIN
        // At a time by the clock, with the words kept out of the command.
        const auto when = QDateTime(QDate(2026, 12, 29), QTime(6, 5), QTimeZone::UTC).toMSecsSinceEpoch();
        const auto words = Outdoors::reminder("omarchy-reminder-5m-1", when, "Water; $(id)", "/run/x");
        QVERIFY(words.contains("--on-calendar=2026-12-29 06:05:00 UTC") && words.contains("Water; $(id)"));
        QVERIFY(!words[words.indexOf("-c") + 1].contains("Water"));
        QSignalSpy reminded(&outdoors, &Outdoors::reminded);
        const double soon = QDateTime::currentMSecsSinceEpoch() + 3600000;
        outdoors.remind(soon, "Hoe");
        QTRY_COMPARE(reminded.size(), 1);
        QVERIFY(!reminded.takeFirst()[1].toBool() && QDir(paths.reminders).isEmpty());
        write(paths.timer, "#!/bin/bash\nprintf '%s\\n' \"$@\" > '" + dir.path().toUtf8() + "/called'\n");
        QFile::setPermissions(paths.timer, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
        outdoors.remind(soon, "Hoe");
        QTRY_COMPARE(reminded.size(), 1);
        QVERIFY(reminded.takeFirst()[1].toBool() && !QDir(paths.reminders).isEmpty());
        QVERIFY(lines(dir.path() + "/called") > 8);
        outdoors.remind(soon - 7200000, "Late");
        QVERIFY(!reminded.takeFirst()[1].toBool());
#endif
    }

    void dayInTheGardenAndTheField() {
        QTemporaryDir dir;
        QFile script(dir.path() + "/Check.mjs");
        QVERIFY(script.open(QIODevice::WriteOnly));
        script.write(R"(
import * as Day from 'qrc:/Day.mjs'
const HOUR = 3600000, near = (ms, hour, minute) => Math.abs(ms - Date.UTC(2026, 5, 21, hour, minute)) < 2.5 * 60000
export function changes() {
    // New York, autumn 2026: the day the clocks go back has an hour more, in spring one less.
    const place = { latitude: 40.7, longitude: -74 }
    for (const [start, hours] of [[Date.UTC(2026, 10, 1, 4), 25], [Date.UTC(2026, 2, 8, 5), 23]]) {
        const end = start + hours * HOUR
        // Move the place round the world until the moon rises in the hour that differs.
        let found = false
        for (let longitude = -180; longitude < 180; longitude += 2) {
            const there = { latitude: 40.7, longitude }, d = Day.day(start, there, end), plain = Day.day(start, there)
            if (d.moonrise >= end || (d.moonrise > 0 && d.moonrise < start)) return "outside"
            if (hours === 25 ? d.moonrise >= start + 24 * HOUR && !plain.moonrise : !d.moonrise && plain.moonrise >= end) found = true
        }
        if (!found) return "hour " + hours
    }
    return ""
}
export function sun() {
    // Greenwich at midsummer: up at 3:43 and down at 20:21, by the almanacs.
    const d = Day.day(Date.UTC(2026, 5, 21), { latitude: 51.48, longitude: 0 })
    if (!near(d.rise, 3, 43) || !near(d.set, 20, 21) || !(d.dawn < d.rise && d.dusk > d.set && d.noon > d.rise)) return "sun"
    const far = Day.day(Date.UTC(2026, 5, 21), { latitude: 78, longitude: 15 })
    if (far.rise !== 0 || far.set !== 0 || far.dawn !== 0) return "midnight sun"
    // Overhead and underfoot are half a lunar day apart.
    if (d.over && d.under && Math.abs(Math.abs(d.over - d.under) - 12.42 * HOUR) > 0.3 * HOUR) return "moon"
    const f = Day.feeding(d)
    if (f.length < 3 || f.some(x => x.to - x.from !== (x.major ? 2 : 1) * HOUR)) return "feeding"
    const plain = { rise: 6 * HOUR, set: 18 * HOUR, over: 12 * HOUR, under: 0, moonrise: 0, moonset: 0 }
    if (Day.rating(plain, 0.25) !== 1 || Day.rating(plain, 0.5) !== 3 || Day.rating(Object.assign({}, plain, { over: 6.5 * HOUR }), 0) !== 4) return "rating"
    return ""
})");
        script.close();
        QQmlEngine engine;
        const auto days = engine.importModule(dir.path() + "/Check.mjs");
        QVERIFY2(!days.isError(), qPrintable(days.toString()));
        QCOMPARE(days.property("sun").call().toString(), QString());
        QCOMPARE(days.property("changes").call().toString(), QString());

        QQmlComponent component(&engine);
        component.setData(R"(import QtQml
import 'qrc:/Outdoors.js' as Outdoors
QtObject { function check() {
    const HOUR = 3600000, day = { rise: 6 * HOUR, noon: 13 * HOUR, set: 20 * HOUR }
    const hours = (warm, wet) => Array.from({ length: 24 }, (_, i) => ({ time: i * HOUR, temperature: warm - Math.abs(i - 15), chance: wet === i ? 80 : 0 }))
    const w = (high, before, today, next) => Outdoors.watering(day, hours(high), high, before, today, next)
    if (w(28, 2, 0, 0).state !== "water" || w(28, 2, 0, 0).short !== 23 || w(28, 2, 8, 4).state !== "rain" || w(28, 24, 1, 1).state !== "enough" || w(2, 0, 0, 0).state !== "frozen" || w(10, 0, 0, 0).state !== "cool") return "state"
    // A forecast without rain still says when.
    const unknown = w(30, NaN, undefined, undefined)
    if (unknown.state !== "water" || !isNaN(unknown.short) || unknown.best.from !== 5.5 * HOUR || !(unknown.best.to >= 7 * HOUR && unknown.best.to <= 9.5 * HOUR) || !unknown.avoid || unknown.avoid.to > unknown.second.from || unknown.avoid.from < unknown.best.to || w(14, 0, 0, 0).avoid) return "times"
    const keys = (high, low, growing, wet, sow) => Outdoors.chores(day, hours(high, wet), high, low, growing, sow || [], []).map(c => c.key).join(" ")
    if (keys(28, 15, true, -1) !== "harvest prune shade hoe slugs") return keys(28, 15, true, -1)
    if (keys(5, 0, false, -1) !== "indoors") return keys(5, 0, false, -1)
    if (!keys(12, 1, true, -1, [1]).includes("sow") || !keys(12, 1, true, -1).includes("cover") || !keys(15, 9, true, 12).includes("beforeRain") || keys(15, 9, true, 6).includes("beforeRain")) return "chores"
    if (Outdoors.rows([{ from: 0, to: 5 }, { from: 3, to: 6 }, { from: 5, to: 9 }]).map(b => b.row).join("") !== "010") return "rows"
    const tides = [{ time: 0, height: 0 }, { time: 6, height: 2 }]
    if (Math.abs(Outdoors.height(tides, 3) - 1) > 1e-9 || Outdoors.height(tides, 6) !== 2 || !isNaN(Outdoors.height(tides, 7))) return "tide"
    const air = [0, 3, 6].map(i => ({ time: i * HOUR, pressure: 1010 - i }))
    if (Outdoors.pressure(air, 3 * HOUR) !== -6 || !isNaN(Outdoors.pressure([], 0))) return "pressure"
    const us = { country: "US", region: "Pennsylvania, United States" }
    if (Object.keys(Outdoors.AGENCIES).length !== 50 || Outdoors.agency(us, true) === Outdoors.agency(us, false) || Outdoors.agency({ country: "DK", region: "Georgia" }, false) !== "") return "agency"
    return ""
} })", {});
        std::unique_ptr<QObject> outdoors(component.create());
        QVERIFY2(outdoors, qPrintable(component.errorString()));
        QVariant result;
        QMetaObject::invokeMethod(outdoors.get(), "check", Q_RETURN_ARG(QVariant, result));
        QCOMPARE(result.toString(), QString());
    }
};

ALMANAC_PART("outdoors", OutdoorsTests)
#include "outdoors_tests.moc"
