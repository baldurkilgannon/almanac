// Sightings round the town.

#include "support/services.h"

#include "animals/wildlife.h"
#include "weather/weather.h"

#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>

class AnimalsTests : public QObject {
    Q_OBJECT

private slots:
    void wildlifePausesBetweenRequests() {
        QTemporaryDir dir;
        FakeWeather service;
        Weather weather(service.paths(dir.path()));
        weather.setForeground(false);
        weather.choose({{"name", "Testby"}, {"latitude", 1}, {"longitude", 2}});
        Wildlife wildlife(&weather, service.wildPaths(dir.path()));
        wildlife.setOn(true);
        wildlife.setViewing(false);
        QTRY_VERIFY(!wildlife.busy());
        QCOMPARE(service.asked.size(), 1);
        wildlife.setViewing(true);
        QTRY_COMPARE(wildlife.birds().size(), 2);
        QCOMPARE(service.asked.size(), 4);
        QSignalSpy told(&wildlife, &Wildlife::told);
        wildlife.describe(7);
        wildlife.describe(7);
        QTRY_VERIFY(!wildlife.busy());
        QCOMPARE(service.asked.size(), 5);
        QCOMPARE(told.size(), 1);
        // One picked while another is being asked about gets its own answer.
        wildlife.describe(7);
        wildlife.describe(9);
        wildlife.describe(8);
        QTRY_COMPARE(told.size(), 3);
        QCOMPARE(told.last().first().toInt(), 8);
        QVERIFY(service.asked.last().startsWith("/wild/taxa/8"));
        QCOMPARE(service.asked.size(), 7);
    }

    void forgetStopsSightings() {
        QTemporaryDir dir;
        FakeWeather service;
        Weather weather(service.paths(dir.path()));
        weather.setForeground(false);
        weather.choose({{"name", "Testby"}, {"latitude", 1}, {"longitude", 2}});
        Wildlife wildlife(&weather, service.wildPaths(dir.path()));
        wildlife.setOn(true);
        weather.forget();
        QTRY_VERIFY(!wildlife.busy());
        QCOMPARE(service.asked.size(), 1);
        QVERIFY(wildlife.birds().isEmpty());
        QVERIFY(!QFile::exists(service.wildPaths(dir.path()).cache));
    }

    void wildlifeAsksOnlyOnceTurnedOn() {
        QTemporaryDir dir;
        FakeWeather service;
        Weather weather(service.paths(dir.path()));
        weather.choose({{"name", "Testby"}, {"latitude", 55.12345}, {"longitude", 10.98765}});
        QTRY_VERIFY(!weather.climate().isEmpty() && !weather.busy());
        service.asked.clear();
        {
            Wildlife wildlife(&weather, service.wildPaths(dir.path()));
            wildlife.refresh();
            wildlife.describe(7);
            QTest::qWait(100);
            QVERIFY(service.asked.isEmpty());

            wildlife.setOn(true);
            QTRY_COMPARE(wildlife.others().size(), 1);
            QCOMPARE(service.asked.size(), 4);
            // Rounded to a tenth of a degree before it is sent.
            for (const QString &line : service.asked)
                QVERIFY2(line.contains("lat=55.1&lng=11.0&"), qPrintable(line));
            // The one without an English name is left out.
            QCOMPARE(wildlife.birds().size(), 2);
            QCOMPARE(wildlife.birds().at(0).toMap().value("name").toString(), QString("Test gull"));
            QVERIFY(!wildlife.birds().at(0).toMap().value("special").toBool());
            QVERIFY(wildlife.birds().at(1).toMap().value("special").toBool());

            QSignalSpy told(&wildlife, &Wildlife::told);
            wildlife.describe(7);
            QTRY_COMPARE(told.size(), 1);
            QCOMPARE(told[0][1].toString(), QString("The test gull is a bird & lives by the sea in many countries of the world."));
            QCOMPARE(told[0][2].toString(), QString("Test gull"));
            QCOMPARE(told[0][3].toMap()["credit"].toString(), "Test & <credit>");
            QCOMPARE(told[0][3].toMap()["url"].toString(), "https://static.inaturalist.org/photo");
            wildlife.describe(8);
            QTRY_COMPARE(told.size(), 2);
            QVERIFY(told[1][3].toMap().isEmpty());
        }
        // The next start reads what was kept; another town asks again.
        service.asked.clear();
        Wildlife again(&weather, service.wildPaths(dir.path()));
        QCOMPARE(again.birds().size(), 2);
        again.refresh();
        QTest::qWait(100);
        QVERIFY(service.asked.isEmpty());
        weather.choose({{"name", "Elsewhere"}, {"latitude", 40.0}, {"longitude", -75.0}});
        QVERIFY(again.birds().isEmpty());
        service.broken = false;
        again.refresh();
        QTRY_COMPARE(again.birds().size(), 2);
        QTRY_VERIFY(!again.busy());
        again.setOn(false);
        QVERIFY(again.birds().isEmpty());
        QVERIFY(!QFile::exists(dir.path() + "/cache/wildlife.json"));
    }
};

ALMANAC_PART("animals", AnimalsTests)
#include "animals_tests.moc"
