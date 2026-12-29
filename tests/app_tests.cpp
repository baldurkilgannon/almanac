// What the C++ shares, and the promise about which services are asked.

#include "support/desktop.h"
#include "support/services.h"

#include "app/backend.h"
#include "app/reminders.h"
#include "app/requests.h"
#include "app/translator.h"
#include "astrology/charts.h"
#include "journal/journal.h"
#include "outdoors/outdoors.h"
#include "settings/look.h"
#include "settings/theme.h"
#include "weather/weather.h"

#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QLockFile>
#include <QRegularExpression>
#include <QSignalSpy>
#include <QTemporaryDir>

class AppTests : public QObject {
    Q_OBJECT

private slots:
#ifdef Q_OS_WIN
    void windowsProfile() {
        const QString roaming = QDir::fromNativeSeparators(qEnvironmentVariable("APPDATA")) + "/Almanac";
        const QString local = QDir::fromNativeSeparators(qEnvironmentVariable("LOCALAPPDATA")) + "/Almanac";
        QCOMPARE(Weather::userPaths().settings, roaming + "/place.json");
        QCOMPARE(Weather::userPaths().state, roaming);
        QCOMPARE(Weather::userPaths().cache, local + "/weather.json");
        QCOMPARE(Journal::userPaths().file, roaming + "/journal.json");
        QCOMPARE(Reminders::userPaths().file, roaming + "/reminders.json");
        QVERIFY(Reminders::needed() && Reminders().lasting());
        QVERIFY(!Backend().omarchy());

        QTemporaryDir dir;
        Reminders::Paths paths{dir.filePath("reminders.json"), {}, false};
        QLockFile other(paths.file + ".waiting");
        QVERIFY(other.tryLock());
        Reminders keeper(paths);
        keeper.add(1, "Expired", [](bool ok) { QVERIFY(ok); });
        QCOMPARE(keeper.wait([] { return QString(); }), 0);
        QVERIFY(keeper.pending());
    }
#endif

#ifndef Q_OS_WIN
    void backendReadsAndChangesSettings() {
        Desktop desktop;
        Backend backend(desktop.paths());
        const QVariantMap moon = backend.plugins().value("moon").toMap();
        QVERIFY(moon.value("installed").toBool());
        QVERIFY(moon.value("onBar").toBool());
        QCOMPARE(moon.value("settings").toMap().value("hemisphere").toString(), QString("north"));
        QCOMPARE(backend.deck(), QString("rider-waite-smith"));

        // Two at once run one after the other, and the file is read back.
        backend.set("moon", "hemisphere", "south");
        backend.set("tarot", "reversals", false);
        QTRY_COMPARE(backend.plugins().value("moon").toMap().value("settings").toMap().value("hemisphere").toString(), QString("south"));
        QTRY_COMPARE(backend.plugins().value("tarot").toMap().value("settings").toMap().value("reversals").toBool(), false);
        QCOMPARE(backend.problem(), QString());
        QCOMPARE(desktop.calls(), QStringList({"bar set baldur.moon hemisphere \"south\" --json", "bar set baldur.tarot reversals false --json"}));

        // Keys a plugin doesn't know, and values already set, are left alone.
        backend.set("moon", "nonsense", 1);
        backend.set("moon", "hemisphere", "south");
        QTest::qWait(150);
        QCOMPARE(desktop.calls().size(), 2);
    }

    void backendNoticesNewDecksAndMissingOnes() {
        Desktop desktop;
        Backend backend(desktop.paths());
        QCOMPARE(backend.decks().size(), 1);
        QVERIFY(makeDeck(desktop.paths().decks + "/mine", R"({"schemaVersion":1,"name":"Mine"})"));
        QTRY_COMPARE(backend.decks().size(), 2);
        backend.set("tarot", "deck", "mine");
        QTRY_COMPARE(backend.deck(), QString("mine"));
        // A deck that goes away leaves the default in use, as in the plugin.
        QVERIFY(QDir(desktop.paths().decks + "/mine").removeRecursively());
        QTRY_COMPARE(backend.deck(), QString("rider-waite-smith"));
    }

    void backendSaysWhatWentWrong() {
        Desktop desktop;
        auto paths = desktop.paths();
        QVERIFY(write(paths.omarchy, "#!/bin/bash\necho 'no shell running' >&2\nexit 1\n"));
        Backend backend(paths);
        backend.set("moon", "hemisphere", "south");
        QTRY_COMPARE(backend.problem(), QString("no shell running"));
        paths.omarchy += "-gone";
        Backend without(paths);
        without.set("moon", "hemisphere", "south");
        QTRY_VERIFY(!without.problem().isEmpty());
    }
#endif

    void backendWithoutOmarchy() {
        QTemporaryDir dir;
        Backend backend({dir.path() + "/shell.json", dir.path() + "/plugins", dir.path() + "/decks", "false", "false"});
        QVERIFY(!backend.plugins().value("tarot").toMap().value("installed").toBool());
        QVERIFY(backend.decks().isEmpty());
        QCOMPARE(backend.deck(), QString());
    }

    // On a desktop without the bar plugins everything comes with Almanac.
    void standsOnItsOwn() {
        QTemporaryDir dir;
        const QString data = QFileInfo(QFINDTESTDATA("../data/tarot")).absolutePath();
        const Backend::Paths paths{{}, {}, dir.path() + "/decks", {}, "true", dir.path() + "/config/options.json", data};
        {
            Backend backend(paths);
            QVERIFY(!backend.omarchy());
            QCOMPARE(backend.decks().size(), 1);
            QCOMPARE(backend.decks()[0].toMap()["missing"].toInt(), 0);
            QCOMPARE(backend.deck(), QString("rider-waite-smith"));
            QVERIFY(backend.cardTexts().size() > 400);
            backend.set("moon", "hemisphere", "south");
            backend.set("moon", "nonsense", 1);
            backend.set("horoscope", "lines", false);
            backend.set("tarot", "reversals", false);
        }
        Backend again(paths);
        const auto setting = [&](const char *plugin, const char *key) { return again.plugins()[plugin].toMap()["settings"].toMap()[key]; };
        QCOMPARE(setting("moon", "hemisphere").toString(), QString("south"));
        QCOMPARE(setting("horoscope", "lines").toBool(), false);
        QCOMPARE(setting("horoscope", "wheelColors").toString(), QString("plain"));
        QVERIFY(!setting("moon", "nonsense").isValid());
        QCOMPARE(setting("tarot", "reversals").toBool(), false);
        QCOMPARE(setting("horoscope", "reasons").toBool(), true);

        Charts charts({dir.path() + "/birth.json", dir.path() + "/people.json", data + "/horoscope"});
        // Everything the day's horoscope is put together from.
        for (int house = 1; house <= 12; ++house) {
            QVERIFY(!charts.words().value(QString("ordinal.%1").arg(house)).toString().isEmpty());
            for (int variant = 0; variant < 2; ++variant)
                for (const char *part : {"head", "text"})
                    QVERIFY(!charts.words().value(QString("house.%1.%2.%3").arg(house).arg(variant).arg(part)).toString().isEmpty());
        }
        for (const char *body : {"Sun", "Moon", "Mercury", "Venus", "Mars", "Jupiter", "Saturn", "Uranus", "Neptune", "Pluto"})
            for (const char *tone : {"meet", "flow", "clash"})
                QVERIFY(charts.words().value(QString("transit.%1.%2").arg(body, tone)).toString().contains("%1"));
        for (const char *point : {"Sun", "Moon", "Mercury", "Venus", "Mars", "Jupiter", "Saturn", "Ascendant", "Midheaven"})
            QVERIFY(charts.words().contains(QString("domain.%1").arg(point)) && charts.words().contains(QString("point.%1").arg(point)));
        QVERIFY(charts.towns().contains("\tCopenhagen\t") || charts.towns().contains("Copenhagen"));
        Theme theme(dir.path());
        Look look(&theme, {dir.path() + "/look.json", {data + "/themes"}});
        QVERIFY(look.themes().size() > 15);

        const QString catalogs = QFileInfo(QFINDTESTDATA("../src/i18n/en.json")).absolutePath();
        QTemporaryDir other;
        QVERIFY(write(other.path() + "/da.json", "{}") && write(other.path() + "/en.json", "{}"));
        QCOMPARE(Translator::firstOf({"xx-XX", "da-DK", "en"}, other.path()), QString("da"));
        QCOMPARE(Translator::firstOf({"en-GB", "da"}, other.path()), QString("en"));
        // A language there is no catalog for is English through and through, dates too.
        QVERIFY(write(other.path() + "/language", "da\n"));
        QCOMPARE(Translator(other.path() + "/language", catalogs).language(), QString("en"));
        QCOMPARE(Translator::firstOf({"xx"}, catalogs), QString("en"));
        // A home that never saw Omarchy: all of it starts, and nothing is kept under its names.
        const QByteArray home = qgetenv("HOME");
        const auto back = qScopeGuard([&] { qputenv("HOME", home); QLocale::setDefault(QLocale::c()); });
        qputenv("HOME", dir.path().toUtf8());
        Translator translator({}, catalogs);
        QVERIFY(!translator.language().isEmpty());
        Theme desktop;
        QVERIFY(desktop.contrast() > 3);
        const auto own = Backend::userPaths();
        const auto birth = Charts::userPaths();
        for (const QString &path : QStringList{own.shellFile, own.plugins, own.decks, own.omarchy, own.own, birth.birth, birth.people, birth.plugin,
                                               Outdoors::userPaths().reminders} + Look::userPaths().themes)
            QVERIFY2(!path.contains("omarchy") && !path.contains("baldur."), qPrintable(path));
        const auto light = Theme::from(QColor("#ffff66"), Qt::white, Qt::black);
        QVERIFY(light.light && light.colors["accent"] != QColor("#ffff66") && light.colors.contains("lighter_background"));
        QCOMPARE(Theme::from(QColor("#3daee9"), QColor("#202326"), Qt::white).colors["accent"], QColor("#3daee9"));
    }

    void retryTimes() {
        const auto now = QDateTime::fromString("2026-01-01T00:00:00Z", Qt::ISODate);
        QCOMPARE(Retry::delay(0, 500, {}, now), 60);
        QCOMPARE(Retry::delay(1, 500, {}, now), 300);
        QCOMPARE(Retry::delay(2, 500, {}, now), 900);
        QCOMPARE(Retry::delay(8, 500, {}, now), 3600);
        QCOMPARE(Retry::delay(0, 429, {}, now), 300);
        QCOMPARE(Retry::delay(0, 429, "7200", now), 7200);
        QCOMPARE(Retry::delay(0, 503, "Thu, 01 Jan 2026 01:00:00 GMT", now), 3601);
    }

    void searchesWaitAndLimitAnswers() {
        QTemporaryDir dir;
        FakeWeather service;
        Weather weather(service.paths(dir.path()));
        Charts charts(service.chartPaths(dir.path()));
        weather.search(" x ");
        charts.search(" x ");
        service.status = "429 Too Many Requests\r\nRetry-After: 7200";
        for (int i = 0; i < 10; ++i) {
            weather.search("test");
            charts.search("test");
        }
        QTRY_VERIFY(weather.searchFailed() && !charts.busy());
        QCOMPARE(charts.trouble(), QString("network"));
        weather.search("test");
        charts.search("test");
        QTest::qWait(100);
        QCOMPARE(service.asked.size(), 2);

        service.status = "200 OK";
        service.extra = QByteArray(250000, ' ');
        Weather other(service.paths(dir.path()));
        other.search("test");
        QTRY_VERIFY(other.searchFailed());
        QVERIFY(other.found().isEmpty());
        QCOMPARE(service.asked.size(), 3);
    }

    void onlyListedServicesAreAsked() {
        // The promise in README.md: nothing is contacted that isn't told there. A new
        // service belongs in this list and in its table, or not in Almanac at all.
        const QStringList listed{"geocoding-api.open-meteo.com", "api.open-meteo.com", "customer-api.open-meteo.com", "archive-api.open-meteo.com",
                                 "marine-api.open-meteo.com", "api.openweathermap.org", "api.pirateweather.net", "api.weather.gov", "api.rainviewer.com",
                                 "api.tidesandcurrents.noaa.gov", "api.inaturalist.org", "www.wikidata.org", "en.wikipedia.org"};
        // In every folder of the sources.
        const auto files = [](const QStringList &kinds) {
            QStringList paths;
            for (QDirIterator it(QFileInfo(QFINDTESTDATA("../src/Main.qml")).absolutePath(), kinds, QDir::Files, QDirIterator::Subdirectories); it.hasNext();)
                paths << it.next();
            return paths;
        };
        const auto textOf = [](const QString &path) {
            QFile file(path);
            return file.open(QIODevice::ReadOnly) ? QString::fromUtf8(file.readAll()) : QString();
        };
        const QRegularExpression address("\"https?://([^/\"%]+)");
        QStringList found;
        const QStringList code = files({"*.cpp", "*.h"}), pages = files({"*.qml", "*.js", "*.mjs"});
        QVERIFY(code.size() > 35 && pages.size() > 80);
        for (const QString &name : code) {
            const QString text = textOf(name);
            QVERIFY2(!text.isEmpty(), qPrintable(name));
            for (const auto &match : address.globalMatch(text))
                if (!listed.contains(match.captured(1)))
                    found << name + ": " + match.captured(1);
            // Each goes out the one way, and says who asks.
            if (!name.endsWith("/requests.h") && text.contains(QRegularExpression("QNetworkRequest( \\w+)?[({]")))
                found << name + ": a request of its own";
        }
        // Pages ask through those classes only.
        for (const QString &name : pages)
            if (const QString text = textOf(name); text.contains("XMLHttpRequest") || text.contains("WebSocket"))
                found << name + ": asks by itself";
        QVERIFY2(found.isEmpty(), qPrintable(found.join('\n')));
    }

    void remindersAreKeptWithoutSystemd() {
        QTemporaryDir dir;
        const QString started = dir.path() + "/started", program = dir.path() + "/almanac";
#ifndef Q_OS_WIN
        QVERIFY(write(program, "#!/bin/sh\necho \"$@\" >> '" + started.toUtf8() + "'\n"));
        QFile::setPermissions(program, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
#endif
        const Reminders::Paths paths{dir.path() + "/data/reminders.json", program, false};
        Reminders keeper(paths);
        keeper.start();
        QVERIFY(!keeper.pending());

        // Set from the garden's day.
        Outdoors outdoors({dir.path() + "/seasons.json", "false", {}, &keeper});
        QVERIFY(outdoors.canRemind() && outdoors.boxed() && !outdoors.lasting());
        QSignalSpy reminded(&outdoors, &Outdoors::reminded);
        const auto now = QDateTime::currentDateTime();
        outdoors.remind(now.toMSecsSinceEpoch() + 600000.0, " Water  the garden ");
        outdoors.remind(now.toMSecsSinceEpoch() + 900000.0, "Mow");
        QCOMPARE(reminded.size(), 2);
        QVERIFY(reminded[0][1].toBool());
#ifndef Q_OS_WIN
        QTRY_VERIFY(QFile::exists(started));
#endif

        QStringList said;
        bool works = true;
        const auto say = [&](const QString &text) { if (works) said << text; return works; };
        const auto nothing = [] { return QString(); };
        QCOMPARE(keeper.tick(now, say, nothing), 60000);
        QVERIFY(said.isEmpty());
        QVERIFY(keeper.tick(now.addSecs(595), say, nothing) <= 6000);
        // One that can't be shown is tried again; one shown is over.
        works = false;
        QVERIFY(keeper.tick(now.addSecs(601), say, nothing) > 0);
        works = true;
        keeper.tick(now.addSecs(602), say, nothing);
        keeper.tick(now.addSecs(603), say, nothing);
        QCOMPARE(said, QStringList{"Water the garden"});
        // Slept through for hours: no use any more.
        QCOMPARE(keeper.tick(now.addSecs(900 + 3700), say, nothing), -1);
        QCOMPARE(said.size(), 1);
        QVERIFY(!keeper.pending());

        // The daily one: once a day, from its hour on, and quiet when nothing wants water.
        Journal journal({dir.path() + "/journal.json", dir.path() + "/units", "false", program, &keeper});
        QVERIFY(!journal.reminding() && journal.canRemind());
        journal.remind(true, 18);
        QVERIFY(journal.reminding());
        QCOMPARE(journal.hour(), 18);
        QVERIFY(!QFile::exists(dir.path() + "/units"));
        said.clear();
        int asked = 0;
        const auto mint = [&] { ++asked; return QString("Water today: Mint"); };
        const auto at = [&](int day, int hour, int minute) { return QDateTime(now.date().addDays(day), QTime(hour, minute)); };
        QVERIFY(keeper.tick(at(1, 17, 59), say, mint) > 0);
        QCOMPARE(asked, 0);
        keeper.tick(at(1, 18, 0), say, mint);
        keeper.tick(at(1, 18, 1), say, mint);
        keeper.tick(at(1, 23, 0), say, mint);
        QCOMPARE(said, QStringList{"Water today: Mint"});
        keeper.tick(at(2, 18, 0), say, nothing);
        keeper.tick(at(2, 19, 0), say, mint);
        QCOMPARE(said.size(), 1);
        // The computer was off at the hour.
        keeper.tick(at(3, 21, 30), say, mint);
        QCOMPARE(said.size(), 2);
        journal.remind(false, 18);
        QVERIFY(!journal.reminding() && !keeper.pending());

        // The one that waits says it, leaves when nothing is left, and is alone.
        const double soon = QDateTime::currentMSecsSinceEpoch() + 1200;
        keeper.add(soon, "Now", [](bool ok) { QVERIFY(ok); });
        QCOMPARE(Reminders(paths).wait(nothing), 0);
        QVERIFY(QDateTime::currentMSecsSinceEpoch() >= soon);
        QVERIFY(!keeper.pending());
        // A damaged file isn't written over.
        QVERIFY(write(paths.file, "{"));
        bool ok = true;
        keeper.add(soon, "Now", [&](bool worked) { ok = worked; });
        QVERIFY(!ok);
    }
};

ALMANAC_PART("app", AppTests)
#include "app_tests.moc"
