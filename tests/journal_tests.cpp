// The journal, and plants and their water.

#include "support/testing.h"

#include "journal/journal.h"

#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTimeZone>

class JournalTests : public QObject {
    Q_OBJECT

private slots:
    void journalKeepsWhatWasSeen() {
        QTemporaryDir dir;
        const Journal::Paths paths{dir.path() + "/data/journal.json", dir.path() + "/units", "true", "/bin/true"};
        const QString today = QDate::currentDate().toString(Qt::ISODate);
        Journal journal(paths);
        QCOMPARE(journal.write({{"name", " A  fox "}, {"kind", "animal"}, {"date", "2026-05-02"}, {"time", "6:30 pm"}, {"place", "By the creek"}, {"note", "Two\nlines"}, {"temperature", 12.5}}), QString());
        QCOMPARE(journal.write({{"name", "Owl"}, {"kind", "nonsense"}, {"date", "2026-06-01"}, {"time", ""}}), QString());
        QCOMPARE(journal.write({{"name", ""}, {"date", today}}), QString("name"));
        QCOMPARE(journal.write({{"name", "Fox"}, {"date", "2026-02-30"}}), QString("date"));
        QCOMPARE(journal.write({{"name", "Fox"}, {"date", today}, {"time", "soon"}}), QString("time"));
        QCOMPARE(journal.write({{"name", "Fox"}, {"date", QDate::currentDate().addDays(1).toString(Qt::ISODate)}}), QString("future"));
        // Read back, newest first, by another window.
        Journal other(paths);
        QCOMPARE(other.entries().size(), 2);
        QCOMPARE(other.entries()[0].toMap()["kind"].toString(), QString("note"));
        QVariantMap fox = other.entries()[1].toMap();
        QCOMPARE(fox["name"].toString(), QString("A fox"));
        QCOMPARE(fox["time"].toString(), QString("18:30"));
        QCOMPARE(fox["note"].toString(), QString("Two\nlines"));
        QCOMPARE(fox["temperature"].toDouble(), 12.5);
        QVERIFY(!fox.contains("code"));
#ifndef Q_OS_WIN
        QCOMPARE(QFile::permissions(paths.file) & (QFile::ReadGroup | QFile::ReadOther), QFile::Permissions());
#endif
        // What each writes is kept by the other.
        QCOMPARE(other.write({{"name", "Heron"}, {"date", "2026-07-01"}}), QString());
        fox["name"] = "Red fox";
        QCOMPARE(journal.write(fox), QString());
        QCOMPARE(journal.entries().size(), 3);
        QCOMPARE(journal.entries()[2].toMap()["name"].toString(), QString("Red fox"));
        journal.remove(fox["id"].toString());
        other.reload();
        QCOMPARE(other.entries().size(), 2);
        // A damaged file is left as it is.
        const QByteArray damaged = "{\"entries\": [";
        QVERIFY(write(paths.file, damaged));
        QCOMPARE(journal.write({{"name", "Fox"}, {"date", today}}), QString("broken"));
        QCOMPARE(journal.keep({{"name", "Fern"}}), QString("broken"));
        QVERIFY(!journal.remove("x"));
        QCOMPARE(journal.problem(), QString("broken"));
        QFile file(paths.file);
        QVERIFY(file.open(QIODevice::ReadOnly));
        QCOMPARE(file.readAll(), damaged);
        file.close(); // Windows cannot replace the file while this reader holds it.
        // What a newer version keeps there stays; what makes no sense is passed over.
        QVERIFY(write(paths.file, R"({"later":7,"entries":[{"id":"a","name":"Bat","date":"2026-05-05"},{"id":"b","name":"","date":"x"},3]})"));
        journal.reload();
        QCOMPARE(journal.entries().size(), 1);
        QCOMPARE(journal.write({{"name", "Bee"}, {"date", "2026-05-06"}}), QString());
        QCOMPARE(readCatalog(paths.file).value("later").toInt(), 7);
        // Nowhere to write: it says so, and doesn't pretend.
        QVERIFY(write(dir.path() + "/flat", "x"));
        Journal nowhere({dir.path() + "/flat/journal.json", {}, "true", {}});
        QCOMPARE(nowhere.write({{"name", "Bee"}, {"date", "2026-05-06"}}), QString("save"));
        QVERIFY(nowhere.entries().isEmpty());

        for (const auto &[said, time] : {std::pair("7", ""), std::pair("7:05", "07:05"), std::pair("07:05", "07:05"), std::pair("7 am", "07:00"), std::pair("12:15 a.m.", "00:15"), std::pair("11:59PM", "23:59"), std::pair("25:00", "")})
            QCOMPARE(Journal::readTime(said), QString(time));
        QVERIFY(Journal::readTime("25:00").isNull() && !Journal::readTime("").isNull());
    }

    void plantsWantWaterByTheWeather() {
        const QDate today(2026, 7, 10);
        const auto days = [&](int from, int to, double high, double rain) {
            QVariantList list;
            for (int i = from; i <= to; ++i)
                list << QVariantMap{{"date", double(today.addDays(i).startOfDay(QTimeZone::UTC).toMSecsSinceEpoch())}, {"high", high}, {"rain", rain}};
            return list;
        };
        const auto plant = [&](const char *where, int need, int ago, int every = 0, const QString &wait = {}) {
            return QVariantMap{{"name", "x"}, {"where", where}, {"need", need}, {"every", every}, {"wait", wait}, {"watered", ago < 0 ? QStringList() : QStringList{today.addDays(-ago).toString(Qt::ISODate)}}};
        };
        const auto due = [&](const QVariantMap &one, const QVariantList &weather) { return Journal::due(one, weather, today); };
        const auto mild = days(-7, 6, 23, 0);
        // Never watered is now; mild and dry is the usual; days late count down.
        QCOMPARE(due(plant("bed", 3, -1), mild)["days"].toInt(), 0);
        QCOMPARE(due(plant("bed", 3, 0), mild)["days"].toInt(), 4);
        QCOMPARE(due(plant("bed", 2, 0), mild)["days"].toInt(), 6);
        QCOMPARE(due(plant("pot", 3, 0), mild)["days"].toInt(), 2);
        QCOMPARE(due(plant("pot", 3, 5), mild)["days"].toInt(), -3);
        QCOMPARE(due(plant("bed", 2, 0), {})["days"].toInt(), 6);
        // Heat brings it forward, cool days and rain put it off, and frost stops it.
        const auto hot = due(plant("bed", 3, 0), days(-7, 6, 34, 0)), cool = due(plant("bed", 3, 0), days(-7, 6, 9, 0)), wet = due(plant("bed", 3, 0), days(-7, 6, 23, 0) + days(2, 2, 23, 30));
        QVERIFY(hot["days"].toInt() < 4 && hot["why"].toString() == "heat");
        QVERIFY(cool["days"].toInt() > 6 && cool["why"].toString() == "cool");
        QVERIFY(wet["days"].toInt() > 4 && wet["why"].toString() == "rain");
        QVERIFY(!due(plant("bed", 3, 0), days(-7, 6, 1, 0)).contains("date"));
        // Rain after it had dried out is a watering too, and weeks without a figure are like the known ones.
        QVERIFY(due(plant("bed", 1, 20), days(-7, 6, 8, 7))["days"].toInt() > 0);
        QCOMPARE(due(plant("bed", 1, 20), days(-7, 6, 23, 0))["days"].toInt(), -10);
        QVERIFY(due(plant("bed", 1, 14), days(-7, 6, 9, 0))["days"].toInt() > 0);
        // In frost nothing outside is watered, however late: not before a milder day, if one is in sight.
        const auto frost = days(-7, -3, 23, 0) + days(-2, 2, 1, 0) + days(3, 6, 12, 0);
        for (const auto &late : {plant("pot", 3, 7), plant("pot", 3, -1), plant("bed", 1, 9, 4)}) {
            QCOMPARE(due(late, frost)["days"].toInt(), 3);
            QCOMPARE(due(late, frost)["why"].toString(), QString("cool"));
            QVERIFY(!due(late, days(-7, 6, 1, 0)).contains("date"));
        }
        QCOMPARE(due(plant("indoors", 3, 7), frost)["days"].toInt(), -2);
        // Rain on the first mild day does the watering.
        const auto thaw = due(plant("pot", 3, 7), days(-7, -1, 23, 0) + days(0, 0, 1, 0) + days(1, 1, 15, 30) + days(2, 6, 15, 0));
        QVERIFY2(thaw["days"].toInt() > 2 && thaw["why"].toString() == "rain", qPrintable(thaw["date"].toString()));
        // A drizzle changes nothing, nor does any weather indoors or for a fixed number of days.
        QCOMPARE(due(plant("bed", 3, 0), days(-7, 6, 23, 1))["days"].toInt(), 4);
        QCOMPARE(due(plant("indoors", 2, 0), days(-7, 6, 34, 20))["days"].toInt(), 9);
        QCOMPARE(due(plant("bed", 3, 1, 3), days(-7, 6, 34, 20))["days"].toInt(), 2);
        // Damp soil waits, and a wait that has passed doesn't.
        QCOMPARE(due(plant("pot", 3, 4, 0, "2026-07-12"), mild)["days"].toInt(), 2);
        QCOMPARE(due(plant("pot", 3, 4, 0, "2026-07-01"), mild)["days"].toInt(), -2);
        QCOMPARE(due(plant("bed", 3, -3), mild)["days"].toInt(), 0);

        QTemporaryDir dir;
        Journal journal({dir.path() + "/journal.json", dir.path() + "/units", "true", "/bin/true"});
        QCOMPARE(journal.keep({{"name", ""}}), QString("name"));
        QCOMPARE(journal.keep({{"name", "Tomatoes"}, {"crop", "tomato"}, {"need", 9}, {"where", "roof"}, {"every", -4}}), QString());
        QVariantMap tomato = journal.plants()[0].toMap();
        QCOMPARE(tomato["need"].toInt(), 3);
        QCOMPARE(tomato["where"].toString(), QString("bed"));
        QCOMPARE(tomato["every"].toInt(), 0);
        QVERIFY(journal.message({}, QDate::currentDate()).contains("Tomatoes"));
        journal.water(tomato["id"].toString());
        journal.water(tomato["id"].toString());
        QCOMPARE(journal.plants()[0].toMap()["watered"].toList().size(), 1);
        QVERIFY(journal.message({}, QDate::currentDate()).isEmpty());
        // Changing it keeps its waterings.
        tomato["name"] = "Cherry tomatoes", tomato["watered"] = QStringList();
        QCOMPARE(journal.keep(tomato), QString());
        QCOMPARE(journal.plants()[0].toMap()["watered"].toList().size(), 1);
        journal.unwater(tomato["id"].toString());
        journal.wait(tomato["id"].toString());
        QCOMPARE(journal.due(journal.plants()[0].toMap(), {})["days"].toInt(), 2);
    }

#ifndef Q_OS_WIN
    void dailyReminderIsSetAndTakenBack() {
        QTemporaryDir dir;
        const QString control = dir.path() + "/systemctl", units = dir.path() + "/units", asked = dir.path() + "/asked";
        QVERIFY(write(control, "#!/bin/sh\necho \"$@\" >> '" + asked.toUtf8() + "'\n"));
        QFile::setPermissions(control, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
        const auto said = [&] { QFile file(asked); return file.open(QIODevice::ReadOnly) ? QString::fromUtf8(file.readAll()) : QString(); };
        const auto unit = [&](const char *end) { QFile file(units + "/almanac-watering." + end); return file.open(QIODevice::ReadOnly) ? QString::fromUtf8(file.readAll()) : QString(); };
        Journal journal({dir.path() + "/journal.json", units, control, "/opt/my apps/100%/almanac"});
        QVERIFY(!journal.reminding());
        QCOMPARE(journal.hour(), 8);
        QSignalSpy changed(&journal, &Journal::changed);
        journal.remind(true, 18);
        QVERIFY(changed.wait());
        QVERIFY(journal.reminding());
        QCOMPARE(journal.hour(), 18);
        QVERIFY(unit("service").contains("ExecStart=\"/opt/my apps/100%%/almanac\" --water\n"));
        QVERIFY(unit("timer").contains("Persistent=true"));
        QCOMPARE(said(), QString("--user daemon-reload\n--user enable almanac-watering.timer\n--user restart almanac-watering.timer\n"));
        journal.remind(false, 18);
        QVERIFY(changed.wait());
        QVERIFY(!journal.reminding() && unit("service").isEmpty() && journal.problem().isEmpty());
        QVERIFY(said().endsWith("--user disable --now almanac-watering.timer\n"));
        // Changed again before systemd has answered: the last word counts.
        journal.remind(true, 7);
        journal.remind(false, 7);
        journal.remind(true, 9);
        QTRY_VERIFY(said().count("restart") == 3);
        QTRY_VERIFY(journal.reminding() && journal.hour() == 9 && !unit("service").isEmpty());
        QTest::qWait(150);
        QVERIFY(journal.reminding());
        journal.remind(false, 9);
        QTRY_VERIFY(!journal.reminding());
        // Where it can't be done nothing is left behind.
        Journal without({dir.path() + "/journal.json", units, "false", "/bin/true"});
        QSignalSpy failed(&without, &Journal::changed);
        without.remind(true, 7);
        QVERIFY(failed.wait());
        QVERIFY(!without.reminding());
        QCOMPARE(without.problem(), QString("timer"));
    }
#endif
};

ALMANAC_PART("journal", JournalTests)
#include "journal_tests.moc"
