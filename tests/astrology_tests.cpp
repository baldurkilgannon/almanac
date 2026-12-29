// Birth charts, people and compatibility.

#include "support/services.h"

#include "astrology/charts.h"

#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTimeZone>

#include <memory>

class AstrologyTests : public QObject {
    Q_OBJECT

private slots:
    void townsAreFoundByStateCode() {
        QQmlEngine engine;
        QQmlComponent component(&engine);
        component.setData("import QtQml\nimport 'qrc:/Places.js' as Places\nQtObject { function count(area) { return Places.find({ text: '\\nnewtown\\tNewtown\\t\\tOhio\\tOH\\tUS\\t39.1\\t-84.4\\t0\\n', zones: ['America/New_York'] }, 'newtown', [area], true, 5).length } }", {});
        QScopedPointer<QObject> object(component.create());
        QVERIFY2(object, qPrintable(component.errorString()));
        for (const auto &[area, count] : {std::pair("oh", 1), std::pair("ohio", 1), std::pair("us", 1), std::pair("tx", 0)}) {
            QVariant said;
            QMetaObject::invokeMethod(object.data(), "count", Q_RETURN_ARG(QVariant, said), Q_ARG(QVariant, area));
            QCOMPARE(said.toInt(), count);
        }
    }

    void birthMoments() {
        QTemporaryDir dir;
        FakeWeather service;
        Charts charts(service.chartPaths(dir.path()));
        const QVariantMap copenhagen{{"zone", "Europe/Copenhagen"}, {"latitude", 55.5}, {"longitude", 12.25}};
        const auto utc = [&](const char *date, const char *time, const QVariantMap &place) {
            const QVariantMap answer = charts.moment(date, time, place, false);
            return answer.contains("problem") ? answer.value("problem").toString()
                                              : QDateTime::fromMSecsSinceEpoch(qint64(answer.value("ms").toDouble()), QTimeZone::UTC).toString("yyyy-MM-dd HH:mm");
        };
        QCOMPARE(utc("1990-7-1", "14:30", copenhagen), QString("1990-07-01 12:30"));
        QCOMPARE(utc("1990-01-01", "", copenhagen), QString("1990-01-01 11:00"));
        // Each town's own noon, 49 minutes before London's.
        QCOMPARE(utc("1850-03-01", "12:00", copenhagen), QString("1850-03-01 11:11"));
        // New York's clocks changed over in November 1883.
        const QVariantMap newYork{{"zone", "America/New_York"}, {"latitude", 40.7}, {"longitude", -74.0}};
        QCOMPARE(utc("1885-06-01", "12:00", newYork), QString("1885-06-01 17:00"));
        QCOMPARE(utc("1880-06-01", "12:00", newYork), QString("1880-06-01 16:56"));
        // Summer time began in February in 1975, lasted all year in the war, and
        // Britain kept it through the winter of 1969.
        QCOMPARE(utc("1975-03-01", "12:00", newYork), QString("1975-03-01 16:00"));
        QCOMPARE(utc("1943-01-15", "12:00", newYork), QString("1943-01-15 16:00"));
        QCOMPARE(utc("1969-01-15", "12:00", {{"zone", "Europe/London"}, {"latitude", 51.5}, {"longitude", -0.1}}), QString("1969-01-15 11:00"));
        // Rome's own time held for the whole country until 1893.
        QCOMPARE(utc("1880-06-01", "12:00", {{"zone", "Europe/Rome"}, {"latitude", 41.9}, {"longitude", 12.5}}), QString("1880-06-01 11:10"));
        QCOMPARE(utc("1990-01-01", "12:00", {{"zone", "UTC"}, {"latitude", 0.0}, {"longitude", 30.0}}), QString("1990-01-01 12:00"));
        // Clocks went from 2 to 3 that night.
        QCOMPARE(utc("2024-03-31", "02:30", copenhagen), QString("zone"));
        QCOMPARE(utc("1990-02-30", "", copenhagen), QString("date"));
        QCOMPARE(utc("1599-12-31", "", copenhagen), QString("date"));
        QCOMPARE(utc("1990-01-01", "25:00", copenhagen), QString("time"));
        QCOMPARE(utc("1990-01-01", "", {{"zone", "Europe/Copenhagen"}, {"latitude", QVariant()}, {"longitude", 1.0}}), QString("place"));
        QCOMPARE(utc("1990-01-01", "", {{"zone", "Nowhere/Land"}, {"latitude", 1.0}, {"longitude", 1.0}}), QString("place"));
        QCOMPARE(charts.moment("1899-12-31", "", copenhagen, true).value("problem").toString(), QString("date"));

        // Newton's Christmas birthday is 4 January today; a preferred date wins, and a bare year is no date.
        const auto claim = [](const char *rank, const char *time, int precision, const char *calendar) {
            return QString("{'rank':'%1','mainsnak':{'datavalue':{'value':{'time':'+%2T00:00:00Z','precision':%3,'calendarmodel':'http://www.wikidata.org/entity/%4'}}}}")
                .arg(rank, time).arg(precision).arg(calendar);
        };
        const auto claims = [](const QStringList &list) {
            return QString("{'claims':{'P569':[%1]}}").arg(list.join(',')).replace(QChar(39), QChar(34)).toUtf8();
        };
        QCOMPARE(Charts::birthDate(claims({claim("normal", "1700-01-01", 11, "Q1985727"), claim("preferred", "1642-12-25", 11, "Q1985786")})), QDate(1643, 1, 4));
        QVERIFY(!Charts::birthDate(claims({claim("normal", "1700-00-00", 9, "Q1985727"), claim("deprecated", "1700-01-01", 11, "Q1985727")})).isValid());
        QVERIFY(!Charts::birthDate("<html>").isValid());
    }

    void peopleAreKeptPrivately() {
        QTemporaryDir dir;
        FakeWeather service;
        const Charts::Paths paths = service.chartPaths(dir.path());
        const QVariantMap place{{"name", "Testby"}, {"zone", "Europe/Copenhagen"}, {"latitude", 55.5}, {"longitude", 12.25}};
        // Saved once without coordinates, as an early version of the plugin did.
        QDir().mkpath(dir.path() + "/state");
        QVERIFY(write(paths.birth, R"({"date":"1990-04-01","time":"14:30","timeKnown":true,"place":"Testby","latitude":null,"longitude":null,"ms":1,"sunSign":"aries"})"));
        Charts charts(paths);
        QCOMPARE(charts.people().size(), 1);
        QVERIFY(!charts.people().first().toMap().value("complete").toBool());

        QCOMPARE(charts.save({{"id", "you"}, {"date", "1990-04-01"}, {"time", "14:30"}, {"place", place}, {"sunSign", "aries"}}).value("id").toString(), QString("you"));
        QVERIFY(charts.people().first().toMap().value("complete").toBool());
        // What the plugin reads: every key it checks, as a number where it wants one.
        QFile birth(paths.birth);
        QVERIFY(birth.open(QIODevice::ReadOnly));
        const QJsonObject saved = QJsonDocument::fromJson(birth.readAll()).object();
        QVERIFY(saved.value("ms").isDouble() && saved.value("latitude").isDouble() && saved.value("longitude").isDouble());
        QCOMPARE(saved.value("zone").toString(), QString("Europe/Copenhagen"));
        QCOMPARE(saved.value("sunSign").toString(), QString("aries"));
        QCOMPARE(saved.value("ms").toDouble(), double(QDateTime(QDate(1990, 4, 1), QTime(12, 30), QTimeZone::UTC).toMSecsSinceEpoch()));

        QCOMPARE(charts.save({{"name", " "}, {"date", "1990-04-01"}, {"place", place}}).value("problem").toString(), QString("name"));
        const QString id = charts.save({{"name", "Zoe"}, {"date", "1991-01-02"}, {"time", ""}, {"place", place}}).value("id").toString();
        QVERIFY(!id.isEmpty());
#ifndef Q_OS_WIN
        const auto mode = QFile::permissions(paths.people);
        QVERIFY(!(mode & (QFile::ReadGroup | QFile::ReadOther)));
#endif

        // Nothing has gone anywhere so far; a search sends the name and only that.
        QVERIFY(service.asked.isEmpty());
        charts.search("ada -haswbstatement:P31=Q9 test");
        QTRY_COMPARE(charts.found().size(), 2);
        QCOMPARE(charts.found().first().toMap().value("name").toString(), QString("Ada Test"));
        QVERIFY(!service.asked.first().contains("Q9") || !service.asked.first().contains("P31%3DQ9"));
        QSignalSpy added(&charts, &Charts::added);
        charts.add("Q2");
        QTRY_COMPARE(charts.trouble(), QString("young"));
        charts.add("Q1");
        QTRY_COMPARE(added.size(), 1);
        QCOMPARE(charts.people().size(), 3);

        Charts again(paths);
        QCOMPARE(again.people().size(), 3);
        QCOMPARE(again.people().at(1).toMap().value("name").toString(), QString("Ada Test"));
        QCOMPARE(again.people().at(1).toMap().value("date").toString(), QString("1815-12-10"));
        QVERIFY(again.people().at(1).toMap().value("complete").toBool());
        QVERIFY(again.remove(id));
        QVERIFY(again.remove("Q1"));
        QCOMPARE(again.people().size(), 1);
        QTRY_COMPARE(charts.people().size(), 1);
        service.broken = true;
        charts.search("anyone");
        QTRY_COMPARE(charts.trouble(), QString("network"));
    }

    void compatibilityHoldsTogether() {
        QQmlEngine engine;
        QQmlComponent component(&engine);
        component.setData("import QtQml\nimport 'qrc:/'\nimport 'qrc:/astro/Synastry.mjs' as Y\nimport 'qrc:/astro/Chart.mjs' as C\nQtObject {\n"
                          "property Pairs p: Pairs {}\n"
                          "function chart(ms, time) { return C.natal({ ms: ms, latitude: 40, longitude: 10, timeKnown: time }) }\n"
                          "function problems() { const bad = [];\n"
                          "for (const k in Y.PAIRS) if (!p.texts[k] || !p.texts[k].easy || !p.texts[k].hard) bad.push(k);\n"
                          "for (const k in p.texts) if (!Y.PAIRS[k]) bad.push('extra ' + k);\n"
                          "for (const s of Y.SIDES) if (!p.sides[s]) bad.push(s);\n"
                          "const a = chart(Date.UTC(1990, 4, 1), true), b = chart(Date.UTC(1985, 10, 20), true), c = chart(Date.UTC(1985, 10, 20), false);\n"
                          "const key = x => [x.pair, x.name, x.tone].join();\n"
                          "if (Y.aspects(a, b).map(key).sort().join() !== Y.aspects(b, a).map(key).sort().join()) bad.push('not the same both ways');\n"
                          "if (Y.aspects(a, c).some(x => x.b === 'Moon' || x.b === 'Ascendant')) bad.push('guesses at a time');\n"
                          "if (Y.levels(a, c, Y.aspects(a, c)).find(l => l.side === 'feeling').level !== 0) bad.push('rates warmth without a time');\n"
                          "if (Y.aspects(a, b, true).some(x => 'spark' in Y.PAIRS[x.pair]) || Y.levels(a, b, [], true).length !== 3) bad.push('attraction and a child');\n"
                          "return bad.join(', ') } }", {});
        std::unique_ptr<QObject> pairs(component.create());
        QVERIFY2(pairs, qPrintable(component.errorString()));
        QVariant result;
        QMetaObject::invokeMethod(pairs.get(), "problems", Q_RETURN_ARG(QVariant, result));
        QCOMPARE(result.toString(), QString());
    }
};

ALMANAC_PART("astrology", AstrologyTests)
#include "astrology_tests.moc"
