// The year, its festivals, and the tree.

#include "support/testing.h"

#include "today/treescene.h"
#include "weather/weather.h"

#include <QFile>
#include <QImage>
#include <QQmlComponent>
#include <QQmlEngine>

#include <memory>

class TodayTests : public QObject {
    Q_OBJECT

private slots:
    void yearTurnsWhenTheSkySays() {
        // Times from astronomy-engine, to the minute, in UTC.
        QQmlEngine engine;
        QQmlComponent component(&engine);
        component.setData("import QtQml\nimport 'qrc:/Year.js' as Year\nQtObject {\n"
                          "function solar(y, l) { return Year.solar(y, l) }\n"
                          "function wheel(now, south) { return Year.wheel(now, south).map(p => p.key).join(' ') }\n"
                          "function holidays(y, country) { return Year.holidays(y, country).map(h => h.key + (new Date(h.ms).getMonth() + 1) + '/' + new Date(h.ms).getDate()).join(' ') }\n"
                          "function shown(now, show) { return Year.upcoming(now, false, 500, show, 'US').map(e => e.kind).join(' ') }\n"
                          "function round(now, show) { let e = { key: 'none', ms: now }; const keys = [];\n"
                          "  for (let i = 0; i < 60; ++i) { const n = Year.beside(e, 1, false, show, 'US'); if (Year.beside(n, -1, false, show, 'US').key !== e.key && i) return 'stuck at ' + n.key; e = n; keys.push(n.key) } return keys.join(' ') }\n"
                          "function month(from, to) { const d = Year.byDay(from, to, false, 'both', 'US'); return Object.keys(d).map(k => k + ':' + d[k].map(e => e.key).join('+')).join(' ') }\n"
                          "function coming(now, south) { return Year.upcoming(now, south, 40).map(e => e.key + new Date(e.ms).getDate()).join(' ') }\n}", {});
        std::unique_ptr<QObject> year(component.create());
        QVERIFY2(year, qPrintable(component.errorString()));
        const auto call = [&](const char *name, const QVariant &a, const QVariant &b) {
            QVariant result;
            QMetaObject::invokeMethod(year.get(), name, Q_RETURN_ARG(QVariant, result), Q_ARG(QVariant, a), Q_ARG(QVariant, b));
            return result;
        };
        const struct { int year, sun; const char *time; } known[] = {
            {1960, 0, "1960-03-20T14:42:00Z"},
            {1960, 90, "1960-06-21T09:42:00Z"},
            {1960, 180, "1960-09-23T00:58:00Z"},
            {1960, 270, "1960-12-21T20:26:00Z"},
            {2026, 0, "2026-03-20T14:45:00Z"},
            {2026, 90, "2026-06-21T08:25:00Z"},
            {2026, 180, "2026-09-23T00:05:00Z"},
            {2026, 270, "2026-12-21T20:50:00Z"},
            {2027, 0, "2027-03-20T20:24:00Z"},
            {2027, 90, "2027-06-21T14:10:00Z"},
            {2027, 180, "2027-09-23T06:01:00Z"},
            {2027, 270, "2027-12-22T02:42:00Z"},
            {2050, 0, "2050-03-20T10:19:00Z"},
            {2050, 90, "2050-06-21T03:32:00Z"},
            {2050, 180, "2050-09-22T19:28:00Z"},
            {2050, 270, "2050-12-21T16:38:00Z"}};
        for (const auto &k : known) {
            const auto expected = QDateTime::fromString(k.time, Qt::ISODate).toMSecsSinceEpoch();
            QVERIFY2(qAbs(call("solar", k.year, k.sun).toDouble() - expected) < 120000, k.time);
        }
        const double now = QDateTime(QDate(2027, 8, 20), QTime(12, 0)).toMSecsSinceEpoch();
        QCOMPARE(call("wheel", now, false).toString(), QString("yule imbolc ostara beltane litha lughnasadh mabon samhain"));
        QCOMPARE(call("wheel", now, true).toString(), QString("litha lughnasadh mabon samhain yule imbolc ostara beltane"));
        const QString north = call("coming", now, false).toString(), south = call("coming", now, true).toString();
        QVERIFY2(north.contains("harvest15") && north.contains("samhain31 allHallows1 allSouls2 martinmas11"), qPrintable(north));
        QVERIFY2(!south.contains("harvest") && south.contains("beltane31 allHallows1"), qPrintable(south));

        // Holidays that move, in years whose dates are known.
        const struct { int year; const char *country, *days; } moving[] = {
            {2027, "US", "kingDay1/18 presidentsDay2/15 easter3/28 goodFriday3/26 mothersDay5/9 memorialDay5/31 fathersDay6/20 laborDay9/6 columbusDay10/11 thanksgiving11/25"},
            {2026, "US", "easter4/5 memorialDay5/25 thanksgiving11/26"},
            {2038, "US", "easter4/25"},
            {2008, "GB", "easter3/23 motheringSunday3/2 fathersDay6/15 boxingDay12/26"},
            {2027, "CA", "victoriaDay5/24 thanksgiving10/11 canadaDay7/1"},
            {2026, "CA", "victoriaDay5/18"},
            {2027, "AU", "mothersDay5/9 fathersDay9/5 anzacDay4/25"},
            {2027, "DK", "workersDay5/1 christmas12/25"}};
        for (const auto &m : moving) {
            const QStringList there = call("holidays", m.year, m.country).toString().split(' ');
            for (const QString &day : QString(m.days).split(' '))
                QVERIFY2(there.contains(day), qPrintable(QString::number(m.year) + m.country + day + ": " + there.join(' ')));
            QCOMPARE(there.filter("independenceDay").isEmpty(), QString(m.country) != "US");
        }
        // The calendar has no festivals of the wheel, and the wheel no holidays.
        const QString plain = call("shown", now, "calendar").toString(), old = call("shown", now, "wheel").toString(), both = call("shown", now, "both").toString();
        QVERIFY(plain.contains("holiday") && plain.contains("season") && plain.contains("full") && !plain.contains("sabbat") && !plain.contains("feast"));
        QVERIFY(old.contains("sabbat") && old.contains("feast") && !old.contains("holiday") && !old.contains("season"));
        QVERIFY(both.contains("sabbat") && both.contains("feast") && both.contains("holiday") && !both.contains("season"));
        // Stepping gets past days with two, over New Year, and back the same way.
        const QString steps = call("round", now, "both").toString();
        QVERIFY2(steps.contains("halloween samhain") && steps.contains("newYearsEve newYear kingDay"), qPrintable(steps));
        QVERIFY(!call("round", now, "calendar").toString().contains("samhain"));
        const auto start = [](int month) { return double(QDateTime(QDate(2027, month, 1), QTime(0, 0)).toMSecsSinceEpoch()); };
        const QString october = call("month", start(10), start(11)).toString();
        QVERIFY2(october.startsWith("11:columbusDay") && october.endsWith("31:halloween+samhain"), qPrintable(october));
    }

    void treeFollowsTheYearAndTheSun() {
        const QSize size(180, 320);
        const auto draw = [&](double month, double sun) { TreeScene::Moment at; at.month = month, at.sun = sun; return TreeScene::draw(size, at); };
        // The mean color of a part of the picture.
        const auto mean = [&](const QImage &image, double x, double y) {
            double sum[3] = {};
            for (int j = 0; j < 30; ++j)
                for (int i = 0; i < 30; ++i) {
                    const QColor c = image.pixelColor(int(x * size.width()) + i, int(y * size.height()) + j);
                    sum[0] += c.red() / 900.0, sum[1] += c.green() / 900.0, sum[2] += c.blue() / 900.0;
                }
            return QList<double>{sum[0], sum[1], sum[2]};
        };
        const auto covered = [&](const QImage &image, double from, double to) {
            int there = 0, all = 0;
            for (int y = 0; y < size.height(); ++y)
                for (int x = int(from * size.width()); x < int(to * size.width()); ++x, ++all)
                    there += image.pixelColor(x, y).alpha() > 0;
            return double(there) / all;
        };
        const QImage july = draw(6.5, 40), october = draw(9.5, 40), january = draw(0.5, 40), night = draw(6.5, -30);
        QCOMPARE(draw(6.5, 40), july);
        // Nothing at the left, all of it at the right, thinning out evenly between.
        QVERIFY(covered(july, 0, 0.05) < 0.02);
        QVERIFY(covered(july, 0.2, 0.4) < covered(july, 0.5, 0.7));
        QCOMPARE(covered(july, 0.85, 1), 1.0);
        // Green in summer, red in autumn, snow on the ground in January, dark at night.
        const auto crown = mean(july, 0.75, 0.38), turned = mean(october, 0.75, 0.38);
        QVERIFY(crown[1] > crown[0] && crown[1] > crown[2]);
        QVERIFY(turned[0] > turned[1] * 1.3);
        QVERIFY(mean(january, 0.8, 0.9)[2] > mean(july, 0.8, 0.9)[2] + 60);
        QVERIFY(mean(night, 0.75, 0.38)[1] < crown[1] / 2);
        // The land lets the page through, the tree doesn't.
        QVERIFY(july.pixelColor(size.width() - 3, 5).alpha() < 255);
        QCOMPARE(july.pixelColor(int(size.width() * 0.75), int(size.height() * 0.42)).alpha(), 255);
        // Every kind draws, is itself, and has a name on the page.
        QFile source(":/Tree.qml");
        QVERIFY(source.open(QIODevice::ReadOnly));
        const QString page = QString::fromUtf8(source.readAll());
        QList<QImage> seen;
        for (const QString &kind : TreeScene::kinds()) {
            TreeScene::Moment at;
            at.tree = kind, at.month = 9.6, at.lush = 0.5, at.snow = 0.1;
            const QImage image = TreeScene::draw(size, at);
            QVERIFY2(!seen.contains(image), qPrintable(kind));
            seen << image;
            QVERIFY2(page.contains(kind + ": qsTr("), qPrintable(kind));
        }
        // Weather: snow whitens, fog and heavy cloud take the color out of the land.
        const auto weather = [&](double snow, double cloud, double fog) { TreeScene::Moment at; at.month = 5.5, at.snow = snow, at.cloud = cloud, at.fog = fog; return TreeScene::draw(size, at); };
        const auto blueness = [&](const QImage &image) { const auto c = mean(image, 0.8, 0.02); return c[2] - c[0]; };
        QVERIFY(mean(weather(1, 0, 0), 0.8, 0.9)[2] > mean(weather(0, 0, 0), 0.8, 0.9)[2] + 60);
        QVERIFY(blueness(weather(0, 1, 0)) < blueness(weather(0, 0, 0)) / 2);
        QVERIFY(weather(0, 0.6, 0.8) != weather(0, 0.6, 0));
        // December runs on into January, and no size is too small to ask for.
        QVERIFY(qAbs(mean(draw(11.999, 40), 0.8, 0.9)[0] - mean(draw(0, 40), 0.8, 0.9)[0]) < 2);
        QVERIFY(TreeScene::draw({0, 0}, {}).isNull());
        QVERIFY(!TreeScene::draw({9, 9}, {}).isNull() && !TreeScene::draw({400, 12}, {}).isNull());
    }

    void treesAreNativeToTheTown() {
        QQmlEngine engine;
        QQmlComponent component(&engine);
        component.setData(R"(import QtQml
import 'qrc:/Biome.js' as Biome
QtObject { function check() {
    // Mean temperature and rain by month, rounded from the usual tables.
    const towns = [
        ["Baltimore", 39.3, -76.6, [1,3,7,13,18,24,26,25,21,15,9,4], [78,74,99,82,96,87,108,88,102,87,79,95], "mild", "whiteOak"],
        ["Burlington", 44.5, -73.2, [-7,-5,0,7,14,19,22,21,16,9,4,-3], [53,45,57,71,90,94,103,90,92,97,69,60], "continental", "sugarMaple"],
        ["Phoenix", 33.4, -112.1, [14,16,19,23,28,33,35,34,32,25,18,13], [22,22,21,6,3,1,23,24,15,14,14,19], "desertHot", "saguaro"],
        ["Seattle", 47.6, -122.3, [6,6,8,10,14,16,19,19,16,12,8,5], [147,95,106,81,49,37,15,25,41,99,160,145], "mediterranean", "douglasFir"],
        ["San Francisco", 37.7, -122.4, [11,12,13,14,14,16,16,17,17,16,14,11], [112,111,83,38,13,4,0,1,2,24,61,116], "mediterranean", "coastLiveOak"],
        ["Miami", 25.8, -80.2, [20,21,23,25,27,28,29,29,28,27,24,22], [46,54,62,86,160,267,187,226,250,193,90,62], "savanna", "cabbagePalm"],
        ["Fairbanks", 64.8, -147.7, [-22,-19,-12,1,9.7,16,17,14,7,-4,-16,-20], [15,11,6,8,15,35,55,48,28,21,17,16], "boreal", "whiteSpruce"],
        ["Denver", 39.7, -105, [0,1,5,9,14,20,24,23,18,11,4,0], [10,11,23,43,55,43,55,40,33,26,15,9], "steppeCold", "cottonwood"],
        ["London", 51.5, -0.1, [5,6,8,10,13,16,19,19,16,12,8,6], [59,45,39,42,46,47,46,53,50,65,67,57], "mild", "englishOak"],
        ["Rome", 41.9, 12.5, [8,8,11,13,18,22,25,25,21,17,12,9], [67,73,58,81,53,34,19,37,73,113,115,81], "mediterranean", "stonePine"],
        ["Nairobi", -1.3, 36.8, [20,20,21,20,19,18,17,18,19,20,19,19], [64,57,93,219,177,35,18,24,29,53,150,101], "", "umbrellaThorn"],
        ["Tokyo", 35.7, 139.7, [5,6,9,14,19,22,26,27,23,18,13,8], [60,57,116,134,140,168,156,155,225,235,96,58], "mild", "cherry"],
        ["Sydney", -33.9, 151.2, [23,23,22,19,16,14,13,14,17,19,20,22], [91,131,117,114,101,142,80,75,63,68,91,73], "mild", "gum"],
        ["Singapore", 1.35, 103.8, [27,27,28,28,28,28,28,28,28,28,27,27], [234,114,170,154,164,135,146,147,124,168,252,331], "rainforest", "coconutPalm"],
        ["Cairo", 30.1, 31.2, [14,15,18,22,26,28,29,29,27,24,19,15], [5,4,4,1,0,0,0,0,0,1,4,6], "desertHot", "datePalm"],
        ["Nuuk", 64.2, -51.7, [-8,-8,-8,-3,1,5,7,7,4,-1,-4,-6], [40,47,50,46,55,62,82,89,88,70,74,54], "tundra", "dwarfBirch"]]
    for (const [name, latitude, longitude, warmth, rain, kind, tree] of towns) {
        const at = { latitude, longitude }, found = Biome.climate(warmth, rain, latitude < 0)
        if (kind && found !== kind) return name + " is " + found
        if (Biome.tree(found, at, warmth) !== tree) return name + " has " + Biome.tree(found, at, warmth)
    }
    // A town not measured yet still gets one.
    if (Biome.climate([], [], false) !== "" || Biome.tree("", { latitude: 40, longitude: -75 }, null) !== "whiteOak") return "unmeasured"
    // Leaves are out by the last frost and turned by the first, on either side of the equator.
    const near = (a, b) => Math.abs(a - b) < 0.03
    const cold = { lastFrost: 140, firstFrost: 260 }, south = { lastFrost: 282, firstFrost: 120 }
    if (!near(Biome.season(140, cold, false), 3.5) || !near(Biome.season(260, cold, false), 9.75) || !near(Biome.season(282, south, true), 3.5)) return "frost"
    if (!near(Biome.season(0, {}, false), 0) || !near(Biome.season(0, {}, true), 6)) return "calendar"
    for (const c of [cold, south, {}]) for (let d = 0; d < 366; ++d) { const s = Biome.season(d, c, c === south); if (!(s >= 0 && s <= 12)) return "season " + d }
    // Every weather code there is looks like something, and rain is not snow.
    for (const code of [0,1,2,3,45,48,51,53,55,56,57,61,63,65,66,67,71,73,75,77,80,81,82,85,86,95,96,99]) {
        const s = Biome.sky(code)
        if (Object.values(s).some(v => !(v >= 0 && v <= 1)) || (s.snow > 0) !== [71,73,75,77,85,86].includes(code) || (s.rain > 0) !== (code > 48 && !(s.snow > 0))) return "code " + code
    }
    // What the forecast says of the snow comes first; a warm hour has none.
    if (Biome.lying({ snow: 0 }, 0, 1) !== 0 || Biome.lying({ snow: 0.2 }, 0, 0) !== 1 || Biome.lying({ temperature: 9 }, 0, 0.8) !== 0 || Biome.lying({ temperature: -4 }, 0, 0.8) !== 0.8 || !(Biome.lying({}, 1, 0) > 0.8)) return "snow"
    return ""
} })", {});
        QScopedPointer<QObject> object(component.create());
        QVERIFY2(object, qPrintable(component.errorString()));
        QVariant said;
        QMetaObject::invokeMethod(object.data(), "check", Q_RETURN_ARG(QVariant, said));
        QCOMPARE(said.toString(), QString());
    }
};

ALMANAC_PART("today", TodayTests)
#include "today_tests.moc"
