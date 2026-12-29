// The whole window, used by mouse and keyboard as a person would.

#include "support/desktop.h"
#include "support/services.h"

#include "animals/wildlife.h"
#include "app/backend.h"
#include "tarot/decks.h"
#include "app/reminders.h"
#include "app/translator.h"
#include "astrology/charts.h"
#include "dictionary/photos.h"
#include "journal/journal.h"
#include "outdoors/outdoors.h"
#include "outdoors/tides.h"
#include "settings/look.h"
#include "settings/theme.h"
#include "today/treescene.h"
#include "weather/weather.h"

#include <QQmlContext>
#include <QDir>
#include <QFile>
#include <QImage>
#include <QJsonDocument>
#include <QJsonObject>
#include <QQmlApplicationEngine>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickItemGrabResult>
#include <QQuickWindow>
#include <QRegularExpression>
#include <QSignalSpy>
#include <QTemporaryDir>

class WindowTests : public QObject {
    Q_OBJECT

private slots:
    // Another language runs longer than English: names and buttons have room for it.
    void longerWordsAreNotCutOff() {
        QTemporaryDir dir;
        const QString catalog = QFileInfo(QFINDTESTDATA("../src/i18n/en.json")).filePath();
        QVERIFY(QFile::copy(catalog, dir.path() + "/en.json"));
        QJsonObject longer = readCatalog(catalog);
        // A third more, and never less than two letters.
        const auto stretch = [](const QString &text) { return text + QString(qMax(2, int(text.size() / 3)), QChar(0xe5)); };
        for (auto it = longer.begin(); it != longer.end(); ++it)
            if (it.value().isString())
                it.value() = stretch(it.key());
        QVERIFY(write(dir.path() + "/xx.json", QJsonDocument(longer).toJson()));
        QVERIFY(write(dir.path() + "/language", "xx\n"));

        Translator translator(dir.path() + "/language", dir.path());
        QCOMPARE(translator.language(), QString("xx"));
        QCoreApplication::installTranslator(&translator);
        Theme theme(dir.path());
        Look look(&theme, {dir.path() + "/look.json", {}});
        QVERIFY(!look.started());
        Desktop desktop;
        Backend backend(desktop.paths());
        FakeWeather service;
        Weather weather(service.paths(dir.path()));
        Charts charts(service.chartPaths(dir.path()));
        Wildlife wildlife(&weather, service.wildPaths(dir.path()));
        PhotoNetwork network(service);
        Photos photos(dir.filePath("photos"), &network);
        Tides tides(&weather, service.tidePaths(dir.path()));
        Outdoors outdoors({dir.path() + "/seasons.json", "true", dir.path() + "/reminders"});
        Journal journal({dir.path() + "/journal.json", dir.path() + "/units", "true", "/bin/true"});
        QCOMPARE(journal.write({{"name", "Fox"}, {"kind", "animal"}, {"date", "2026-05-01"}}), QString());
        QCOMPARE(journal.keep({{"name", "Mint"}, {"need", 3}, {"where", "pot"}}), QString());
        QQmlApplicationEngine engine;
        const std::pair<const char *, QObject *> parts[] = {{"translator", &translator}, {"theme", &theme}, {"look", &look}, {"backend", &backend}, {"weather", &weather},
            {"charts", &charts}, {"wildlife", &wildlife}, {"photos", &photos}, {"tides", &tides}, {"outdoors", &outdoors}, {"journal", &journal}};
        for (const auto &[name, part] : parts)
            engine.rootContext()->setContextProperty(name, part);
        engine.load(QUrl("qrc:/Main.qml"));
        QVERIFY(!engine.rootObjects().isEmpty());
        auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
        QVERIFY(QTest::qWaitForWindowExposed(window));

        QStringList cut;
        const std::function<void(QQuickItem *)> search = [&](QQuickItem *at) {
            if (!at->isVisible())
                return;
            if (at->property("truncated").toBool())
                cut << at->property("text").toString() + QString(" (%1 of %2)").arg(at->width()).arg(at->implicitWidth());
            for (QQuickItem *child : at->childItems())
                search(child);
        };
        auto *setup = item(window->contentItem(), "setup");
        QVERIFY(setup && setup->property("item").value<QQuickItem *>());
        for (int step = 0; step < 4; ++step) {
            setup->property("item").value<QQuickItem *>()->setProperty("step", step);
            QTest::qWait(60);
            search(window->contentItem());
        }
        look.setStarted(true);
        const int pages = window->property("pages").toList().size();
        QVERIFY(pages > 8);
        for (int page = 0; page < pages; ++page) {
            window->setProperty("page", page);
            QTest::qWait(60);
            search(window->contentItem());
        }
        cut.removeDuplicates();
        QCoreApplication::removeTranslator(&translator);
        QVERIFY2(cut.isEmpty(), qPrintable(cut.join('\n')));
    }

    void windowLoadsAndAnswersTheKeyboard() {
        // A temp language and theme, so the test never depends on the desktop's.
        QTemporaryDir dir;
        Translator translator(dir.path() + "/language");
        QCoreApplication::installTranslator(&translator);
        Theme theme(dir.path());
        QDir().mkpath(dir.path() + "/themes/pale-moon");
        QVERIFY(write(dir.path() + "/themes/pale-moon/colors.toml", "accent = \"#aa0000\"\nbackground = \"#fafafa\"\nforeground = \"#202020\"\n"));
        Look look(&theme, {dir.path() + "/look.json", {dir.path() + "/themes"}});
        Desktop desktop;
        QVERIFY(makeDeck(desktop.paths().decks + "/second", [] {
            QJsonObject readings;
            for (const QString &id : Decks::cardIds())
                readings[id + ".up.ask"] = readings[id + ".down.ask"] = "Second asks.";
            return QJsonDocument(QJsonObject{{"schemaVersion", 1}, {"name", "Second"}, {"readings", readings}}).toJson();
        }()));
#ifdef Q_OS_WIN
        Backend backend({{}, desktop.paths().plugins, desktop.paths().decks, {}, {}, dir.path() + "/options.json", {}});
#else
        Backend backend(desktop.paths());
#endif
        FakeWeather service;
        Weather weather(service.paths(dir.path()));
        Charts charts(service.chartPaths(dir.path()));
        Wildlife wildlife(&weather, service.wildPaths(dir.path()));

        PhotoNetwork network(service);
        Photos photos(dir.filePath("photos"), &network);
        Tides tides(&weather, service.tidePaths(dir.path()));
#ifdef Q_OS_WIN
        Reminders keeper({dir.filePath("reminders.json"), {}, false});
        Outdoors outdoors({dir.filePath("seasons.json"), {}, {}, &keeper});
        Journal journal({dir.filePath("journal.json"), {}, {}, {}, &keeper});
#else
        const QString timer = dir.path() + "/timer";
        write(timer, "#!/bin/bash\n");
        QFile::setPermissions(timer, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
        Outdoors outdoors({dir.path() + "/seasons.json", timer, dir.path() + "/reminders"});
        Journal journal({dir.path() + "/journal.json", dir.path() + "/units", "true", "/bin/true"});
#endif
        QQmlApplicationEngine engine;
        engine.rootContext()->setContextProperty("photos", &photos);
        QStringList warnings;
        connect(&engine, &QQmlEngine::warnings, this, [&](const QList<QQmlError> &errors) {
            for (const auto &error : errors)
                warnings << error.toString();
        });
        engine.rootContext()->setContextProperty("translator", &translator);
        engine.rootContext()->setContextProperty("theme", &theme);
        engine.rootContext()->setContextProperty("look", &look);
        engine.rootContext()->setContextProperty("backend", &backend);
        engine.rootContext()->setContextProperty("weather", &weather);
        engine.rootContext()->setContextProperty("charts", &charts);
        engine.rootContext()->setContextProperty("wildlife", &wildlife);
        engine.rootContext()->setContextProperty("tides", &tides);
        engine.rootContext()->setContextProperty("outdoors", &outdoors);
        engine.rootContext()->setContextProperty("journal", &journal);
        QCOMPARE(look.year(), QString("calendar"));
        engine.load(QUrl("qrc:/Main.qml"));
        QVERIFY(!engine.rootObjects().isEmpty());
        auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
        QVERIFY(window);
        QVERIFY(QTest::qWaitForWindowExposed(window));
        window->requestActivate();
        QVERIFY(QTest::qWaitForWindowActive(window));

        // Somebody new gets the setup first, and nothing is asked of anyone by going through it.
        {
            auto *setup = item(window->contentItem(), "setup");
            const auto press = [&](const QString &name) {
                auto *target = item(setup, name);
                QVERIFY2(target && target->isVisible(), qPrintable(name));
                for (QPointF was(-1, -1); was != target->mapToScene({0, 0}); QTest::qWait(25))
                    was = target->mapToScene({0, 0});
                QTest::mouseClick(window, Qt::LeftButton, {}, target->mapToScene(QPointF(target->width() / 2, target->height() / 2)).toPoint());
            };
            const auto title = [&] { return item(setup, "setupTitle")->property("text").toString(); };
            QCOMPARE(title(), QString("Welcome to Almanac"));
            QTest::keyClick(window, Qt::Key_2);
            QCOMPARE(window->property("page").toInt(), 0);
            press("style.soft");
            QTRY_COMPARE(look.style(), QString("soft"));
            look.reset();
            QTest::keyClick(window, Qt::Key_Return);
            QTRY_COMPARE(title(), QString("Where are you?"));
            press("units.true");
            QTRY_VERIFY(weather.imperial());
            press("units.false");
            press("setupNext");
            QTRY_COMPARE(title(), QString("What would you like to see?"));
            press("showHunting");
            QTRY_VERIFY(!look.hunting());
            press("showHunting");
            press("year.wheel");
            QTRY_COMPARE(look.year(), QString("wheel"));
            press("setupNext");
            for (const char *name : {"enableRadar", "animalsNear", "tidesNear", "alwaysPictures"}) {
                QTRY_VERIFY2(item(setup, name), name);
                QVERIFY2(!item(setup, name)->property("checked").toBool(), name);
            }
            press("animalsNear");
            QTRY_VERIFY(wildlife.on());
            press("animalsNear");
            QTRY_VERIFY(!wildlife.on());
            press("setupBack");
            QTRY_COMPARE(title(), QString("What would you like to see?"));
            press("setupNext");
            QTRY_COMPARE(title(), QString("What may Almanac look up?"));
            press("setupNext");
            QTRY_VERIFY(look.started());
            QTRY_VERIFY(!setup->property("active").toBool());
            QTest::qWait(50);
            QVERIFY2(service.asked.isEmpty() && network.sent.isEmpty(), "asked something before a town was picked");
        }

        const auto click = [&](const QString &name) {
            auto *target = item(window->contentItem(), name);
            QVERIFY2(target, qPrintable(name));
            // Scrolled to, as a person would.
            for (auto *page = target->parentItem(); page; page = page->parentItem()) {
                if (!page->property("contentY").isValid() || page->property("contentHeight").toDouble() <= page->height())
                    continue;
                const double top = target->mapToItem(page, QPointF(0, 0)).y(), low = top + target->height();
                if (top < 0 || low > page->height())
                    page->setProperty("contentY", qBound(0.0, page->property("contentY").toDouble() + (top + low - page->height()) / 2,
                                                         page->property("contentHeight").toDouble() - page->height()));
            }
            // Once the page has settled, or the click lands where the thing just was.
            for (QPointF was(-1, -1); was != target->mapToScene({0, 0}); QTest::qWait(25))
                was = target->mapToScene({0, 0});
            QTest::mouseClick(window, Qt::LeftButton, {}, target->mapToScene(QPointF(target->width() / 2, target->height() / 2)).toPoint());
        };
        const auto setting = [&](const char *plugin, const char *key) {
            return backend.plugins().value(plugin).toMap().value("settings").toMap().value(key);
        };

        // Round the wheel of the year, by key and by click.
        auto *sabbat = item(window->contentItem(), "sabbat");
        QVERIFY(sabbat);
        click("wheel.samhain");
        QTRY_COMPARE(sabbat->property("text").toString(), QString("Samhain"));
        QCOMPARE(sabbat->property("font").value<QFont>().family(), QString("Manaspace"));
        QTest::keyClick(window, Qt::Key_Right);
        QCOMPARE(sabbat->property("text").toString(), QString("Yule"));

        // The same year as a calendar, by click and by key, and both at once.
        auto *yearWheel = item(window->contentItem(), "yearWheel"), *calendar = item(window->contentItem(), "calendar");
        QVERIFY(yearWheel->isVisible() && !calendar->isVisible());
        look.setYear("calendar");
        QTRY_VERIFY(calendar->isVisible() && !yearWheel->isVisible());
        QVERIFY(sabbat->property("text").toString() != "Yule");
        calendar->setProperty("month", 2027 * 12 + 9);
        QTest::qWait(50);
        const double high = calendar->height();
        click("date.31");
        QTRY_COMPARE(sabbat->property("text").toString(), QString("Halloween"));
        QTest::keyClick(window, Qt::Key_Right);
        QVERIFY(sabbat->property("text").toString() != "Halloween");
        QCOMPARE(calendar->property("month").toInt(), 2027 * 12 + 10);
        click("monthAfter");
        QCOMPARE(calendar->property("month").toInt(), 2027 * 12 + 11);
        QCOMPARE(calendar->height(), high);
        // Whatever is picked, and however much there is to tell of it, the calendar keeps its size.
        const double broad = calendar->width();
        QVERIFY(broad > 200);
        int told = 0;
        for (int month = 2027 * 12; month < 2027 * 12 + 12; ++month) {
            calendar->setProperty("month", month);
            QTest::qWait(10);
            for (int day = 1; day <= 31; ++day) {
                auto *date = item(calendar, QString("date.%1").arg(day));
                if (!date || date->property("events").toList().isEmpty())
                    continue;
                ++told;
                QVERIFY(QMetaObject::invokeMethod(calendar, "picked", Q_ARG(QVariant, date->property("events").toList().first())));
                QTest::qWait(5);
                QCOMPARE(calendar->width(), broad);
                QCOMPARE(calendar->height(), high);
            }
        }
        QVERIFY(told > 30);
        calendar->setProperty("month", 2027 * 12 + 11);
        QTRY_COMPARE(item(window->contentItem(), "month")->property("text").toString(), QString("December 2027"));
        look.setYear("both");
        QTRY_VERIFY(calendar->isVisible() && yearWheel->isVisible());
        calendar->setProperty("month", 2027 * 12 + 9);
        QTest::qWait(50);
        click("date.31");
        QTRY_COMPARE(sabbat->property("text").toString(), QString("Halloween"));
        click("date.31");
        QTRY_COMPARE(sabbat->property("text").toString(), QString("Samhain"));
        // The wheel has its own words beside it, and leaves the calendar's alone.
        auto *beside = item(window->contentItem(), "wheelsabbat");
        QTRY_VERIFY(beside->isVisible());
        QTRY_COMPARE(beside->property("text").toString(), QString("Samhain"));
        yearWheel->metaObject()->invokeMethod(yearWheel, "picked", Q_ARG(QString, "litha"));
        QTRY_COMPARE(beside->property("text").toString(), QString("Litha"));
        QCOMPARE(sabbat->property("text").toString(), QString("Samhain"));
        look.setYear("wheel");
        // Each style draws the wheel its own way.
        QList<QImage> faces;
        for (const char *style : {"soft", "paper", "plain", "pixel"}) {
            look.setStyle(style);
            QTest::qWait(120);
            const auto grab = item(window->contentItem(), "wheelFace")->grabToImage();
            QSignalSpy ready(grab.data(), &QQuickItemGrabResult::ready);
            QVERIFY(ready.wait());
            QVERIFY2(!faces.contains(grab->image()), style);
            faces << grab->image();
        }
        QTRY_VERIFY(!calendar->isVisible());
        click("wheel.yule");
        QTRY_COMPARE(sabbat->property("text").toString(), QString("Yule"));

        // The holiday explained, and on to the dictionary.
        auto *info = window->findChild<QObject *>("info");
        const auto entryName = [&](const char *of) { return item(item(window->contentItem(), of), "entryName")->property("text").toString(); };
        QTest::keyClick(window, Qt::Key_I);
        QTRY_VERIFY(info->property("opened").toBool());
        QCOMPARE(info->property("entry").toMap().value("key").toString(), QString("yule"));
        QTest::keyClick(window, Qt::Key_Escape);
        QTRY_VERIFY(!info->property("visible").toBool());
        click("moreAbout");
        QTRY_VERIFY(info->property("opened").toBool());
        QTest::qWait(300);
        auto *toDictionary = window->findChild<QQuickItem *>("toDictionary");
        QVERIFY(toDictionary);
        QTest::mouseClick(window, Qt::LeftButton, {}, toDictionary->mapToScene(QPointF(20, 20)).toPoint());
        QTRY_VERIFY(!info->property("visible").toBool());
        QTRY_COMPARE(entryName("entry"), QString("Yule"));
        QTest::keyClick(window, Qt::Key_Down);
        QCOMPARE(entryName("entry"), QString("Imbolc"));
        auto *dictionary = window->findChild<QObject *>("dictionaryPage");
        QVERIFY(dictionary);
        dictionary->setProperty("chosen", "animal.fox");
        QTRY_COMPARE(entryName("entry"), QString("Fox"));
        QTest::qWait(100);
        QVERIFY(network.sent.isEmpty());
        click("showPicture");
        auto *photo = item(item(window->contentItem(), "entry"), "entryPhoto");
        QVERIFY(photo);
        QTRY_COMPARE(photo->property("status").toInt(), 1);
        QCOMPARE(network.sent.size(), 2);
        QCOMPARE(item(item(window->contentItem(), "entry"), "photoCredit")->property("text").toString(), "Wikimedia Commons");
        dictionary->setProperty("chosen", "plant.tomato");
        QTRY_COMPARE(entryName("entry"), QString("Tomatoes"));
        QTest::qWait(100);
        QCOMPARE(network.sent.size(), 2);
        click("alwaysPictures");
        QTRY_COMPARE(network.sent.size(), 4);
        QVERIFY(network.sent.at(2).url().path().endsWith("/Tomato"));
        QCOMPARE(network.sent.last().url(), QUrl("https://upload.wikimedia.org/wikipedia/commons/thumb/test.jpg"));
        QTRY_COMPARE(photo->property("status").toInt(), 1);
        click("alwaysPictures");
        QVERIFY(!look.alwaysPictures());
        // Typing searches, and Q is only a letter.
        QTest::keyClick(window, Qt::Key_Slash);
        for (const char c : {'r', 'e', 't', 'r', 'o', 'g'})
            QTest::keyClick(window, c);
        QTRY_COMPARE(entryName("entry"), QString("Retrograde"));
        QTest::keyClick(window, 'q');
        QTest::keyClick(window, Qt::Key_Escape);
        click("order.true");
        QTest::keyClick(window, Qt::Key_1);

        // The tree stands on Today, without a name until a town is known.
        QTRY_VERIFY(item(window->contentItem(), "scene"));
        QVERIFY(TreeScene::kinds().contains(item(window->contentItem(), "scene")->property("tree").toString()));
        QVERIFY(!item(window->contentItem(), "treeName")->isVisible());

        // Search for a town by typing, digits and all, and pick it.
        click("askTown");
        QTRY_VERIFY(item(window->contentItem(), "town")->isVisible());
        click("town");
        for (const char c : {'q', '3', 't'})
            QTest::keyClick(window, c);
        QCOMPARE(item(window->contentItem(), "town")->property("text").toString(), QString("q3t"));
        QTest::keyClick(window, Qt::Key_Return);
        QTRY_VERIFY(item(window->contentItem(), "found.0"));
        QTest::qWait(100);
        click("found.0");
        QTRY_VERIFY(!weather.climate().isEmpty() && !weather.days().isEmpty());
        QCOMPARE(service.asked.filter("/search").size(), 1);
        QTRY_COMPARE(item(window->contentItem(), "place")->property("text").toString(), QString("Testby, North, Denmark"));
        // Its climate says what grows there: Denmark, with cold winters.
        QCOMPARE(weather.climate().value("warmth").toList().size(), 12);
        QCOMPARE(weather.climate().value("rain").toList().size(), 12);
        // The made-up pressure climbs one a hour from 1000 at midnight.
        QTRY_VERIFY(item(window->contentItem(), "barometer"));
        const double pressure = item(window->contentItem(), "barometer")->property("value").toDouble(), clock = QTime::currentTime().msecsSinceStartOfDay() / 3600000.0;
        QVERIFY2(clock > 22.9 || qAbs(pressure - 1000 - clock) < 0.1, qPrintable(QString::number(pressure)));
        QVERIFY(!item(window->contentItem(), "pressure")->property("text").toString().isEmpty());
        QTRY_VERIFY(item(window->contentItem(), "frostDates")->property("text").toString().contains("10 April"));
        QVERIFY(item(window->contentItem(), "frost")->property("text").toString().contains("-3"));
        // A plant, added with its thirst from the suggestions, watered and edited.
        QTest::keyClick(window, Qt::Key_4);
        click("addPlant");
        for (const char c : {'t', 'o', 'm', 'a'})
            QTest::keyClick(window, c);
        QTRY_VERIFY(item(window->contentItem(), "suggested.0"));
        click("suggested.0");
        QCOMPARE(item(window->contentItem(), "plantNeed")->property("value").toInt(), 3);
        // The made-up town is freezing, which would leave one outside at rest.
        click("plantWhere.indoors");
        click("savePlant");
        QTRY_COMPARE(journal.plants().size(), 1);
        QCOMPARE(journal.plants()[0].toMap()["crop"].toString(), QString("tomato"));
        QTRY_COMPARE(item(window->contentItem(), "plantDue.0")->property("text").toString(), QString("Water today"));
        click("water.0");
        QCOMPARE(journal.plants()[0].toMap()["watered"].toList().size(), 1);
        QTRY_VERIFY(item(window->contentItem(), "plantDue.0")->property("text").toString() != "Water today");
        click("editPlant.0");
        click("plantFixed.true");
        click("savePlant");
        QTRY_VERIFY(item(window->contentItem(), "plantWrong")->isVisible());
        click("plantDays");
        QTest::keyClick(window, Qt::Key_5);
        click("savePlant");
        QTRY_COMPARE(journal.plants()[0].toMap()["every"].toInt(), 5);
        QTRY_COMPARE(item(window->contentItem(), "plantDue.0")->property("text").toString(), QString("Water in 5 days"));

        // One that does well in the town's climate, by its explanation.
        QTRY_VERIFY(item(window->contentItem(), "grows.foxglove"));
        QMetaObject::invokeMethod(item(window->contentItem(), "grows.foxglove"), "clicked");
        QTRY_VERIFY(info->property("opened").toBool());
        QVERIFY(info->property("entry").toMap().value("text").toString().contains("grows wild in this part of the world"));
        QMetaObject::invokeMethod(window->findChild<QObject *>("growOne"), "clicked");
        QTRY_COMPARE(item(window->contentItem(), "plantName")->property("text").toString(), QString("Foxglove"));
        QTRY_VERIFY(!info->property("visible").toBool());
        QTest::keyClick(window, Qt::Key_Escape);
        QTRY_VERIFY(!item(window->contentItem(), "plantName")->isVisible());

        // A form left open on a hidden page doesn't keep the shortcuts.
        click("addPlant");
        QVERIFY(window->property("typing").toBool());
        QMetaObject::invokeMethod(window, "go", Q_ARG(QVariant, "moon"));
        QTRY_VERIFY(!window->property("typing").toBool());
        QTest::keyClick(window, Qt::Key_4);
        QTRY_VERIFY(item(window->contentItem(), "plantName")->isVisible());
        QTest::keyClick(window, Qt::Key_Escape);

        // An animal, from its entry to the journal, changed and taken out again.
        QMetaObject::invokeMethod(window, "saw", Q_ARG(QVariant, QVariant::fromValue(QVariantMap{{"kind", "animal"}, {"name", "Red Fox"}})));
        QTRY_VERIFY(item(window->contentItem(), "entryWhat"));
        QCOMPARE(item(window->contentItem(), "entryWhat")->property("text").toString(), QString("Red Fox"));
        QCOMPARE(item(window->contentItem(), "entryPlace")->property("text").toString(), QString("Testby"));
        click("saveEntry");
        QTRY_COMPARE(journal.entries().size(), 1);
        QCOMPARE(journal.entries()[0].toMap()["place"].toString(), QString("Testby"));
        QCOMPARE(journal.entries()[0].toMap()["temperature"].toInt(), journal.entries()[0].toMap()["time"].toString().left(2).toInt());
        // The weather goes with the time that is given, not the time of writing. Midnight, as later may be yet to come.
        for (const auto &[time, there] : {std::pair("0:00", true), std::pair("", false), std::pair("0:00", true)}) {
            QTRY_VERIFY(item(window->contentItem(), "editEntry.0"));
            click("editEntry.0");
            item(window->contentItem(), "entryTime")->setProperty("text", time);
            click("saveEntry");
            const auto entry = journal.entries()[0].toMap();
            QCOMPARE(entry.contains("temperature"), there);
            QCOMPARE(entry["temperature"].toInt(), 0);
        }
        QTRY_COMPARE(item(window->contentItem(), "entryTitle.0")->property("text").toString(), QString("Red Fox"));
        QVERIFY(item(window->contentItem(), "entryFacts.0")->property("text").toString().contains("Testby"));
        // Letters typed into the form are letters.
        click("editEntry.0");
        click("entryNote");
        for (const char c : {'q', 'j', '1'})
            QTest::keyClick(window, c);
        click("saveEntry");
        QTRY_COMPARE(journal.entries()[0].toMap()["note"].toString(), QString("qj1"));
        click("editEntry.0");
        click("removeEntry");
        QCOMPARE(journal.entries().size(), 1);
        click("removeEntry");
        QTRY_VERIFY(journal.entries().isEmpty());
        QTest::keyClick(window, Qt::Key_2);

        // Twelve hours ahead, then a day closer up, the next one, and back.
        QCOMPARE(item(window->contentItem(), "nextHours")->property("hours").toList().size(), 12);
        // Graphs of what the forecast has, and nothing for the wind it lacks.
        for (const char *graph : {"graph.warmth", "graph.sky", "graph.rain", "graph.pressure"})
            QVERIFY2(item(window->contentItem(), graph)->isVisible(), graph);
        QVERIFY(!item(window->contentItem(), "graph.wind")->isVisible());
        auto *graphs = item(window->contentItem(), "graphs");
        QCOMPARE(graphs->property("days").toList().size(), 7);
        // They are below today's part, so scroll there.
        QQuickItem *page = graphs;
        while (page && !page->property("contentY").isValid())
            page = page->parentItem();
        QVERIFY(page);
        page->setProperty("contentY", graphs->mapToItem(page->property("contentItem").value<QQuickItem *>(), {0, 0}).y());
        QCOMPARE(graphs->mapToItem(page, {0, 0}).y(), 0.0);
        // Pointing at 03:00 on the second day tells of that hour, and of the day's rain so far.
        const auto point = [&](double hours) {
            const double x = graphs->width() * hours / (7 * 24);
            auto *plot = item(graphs, "plot");
            QTest::mouseMove(window, plot->mapToScene(QPointF(x, 20)).toPoint());
        };
        point(27);
        QTRY_COMPARE(graphs->property("hour").toMap()["temperature"].toInt(), 3);
        QVERIFY(graphs->property("pointed").toDouble() > 0);
        QCOMPARE(graphs->property("soFar").toDouble(), 8.0);
        QTest::mouseMove(window, QPoint(5, 5));
        QTRY_COMPARE(graphs->property("pointed").toDouble(), 0.0);
        // Whatever hour is pointed at, nothing around the numbers moves.
        const QSize usual = window->size();
        for (const int wide : {760, 900, 1060, 1300}) {
            window->resize(wide, usual.height());
            QTRY_COMPARE(window->contentItem()->width(), wide);
            QTest::qWait(60);
            const auto places = [&] {
                QStringList list;
                std::function<void(QQuickItem *)> look_ = [&](QQuickItem *at) {
                    if (at->property("legend").toBool())
                        list << QString("%1 %2 %3").arg(at->mapToItem(graphs, {0, 0}).x()).arg(at->mapToItem(graphs, {0, 0}).y()).arg(at->height());
                    for (auto *child : at->childItems())
                        look_(child);
                };
                look_(graphs);
                return list << QString::number(graphs->height());
            };
            graphs->setProperty("pointed", 0);
            QTest::qWait(30);
            const QStringList still = places();
            QVERIFY(still.size() > 4);
            for (const auto &hour : graphs->property("hours").toList()) {
                graphs->setProperty("pointed", hour.toMap()["time"]);
                QCoreApplication::processEvents();
                QTest::qWait(1);
                QCOMPARE(places(), still);
            }
        }
        graphs->setProperty("pointed", 0);
        window->resize(usual);
        click("day.0");
        QObject *closer = window->findChild<QObject *>("dayWeather");
        QTRY_VERIFY(closer->property("opened").toBool());
        QCOMPARE(closer->property("hours").toList().size(), 12);
        QTest::keyClick(window, Qt::Key_Right);
        QTRY_COMPARE(closer->property("index").toInt(), 1);
        QTest::keyClick(window, Qt::Key_Escape);
        QTRY_VERIFY(!closer->property("visible").toBool());
        QVERIFY(item(window->contentItem(), "sunrise")->property("text").toString().size() > 3);

        // Tomorrow's garden work, with a reminder for a job.
        QTest::keyClick(window, Qt::Key_4);
        QTRY_VERIFY(item(window->contentItem(), "gardenChart"));
        QTest::qWait(100);
        click("gardenDay.1");
        QTRY_VERIFY(!item(window->contentItem(), "watering")->property("text").toString().isEmpty());
        QVERIFY(item(window->contentItem(), "gardenChart")->isVisible());
        auto *chart = item(window->contentItem(), "gardenChart");
        QVERIFY(!chart->property("jobs").toList().isEmpty());

        // Fishing: tides only once asked for, then a season of one's own, typed.
        QTest::keyClick(window, Qt::Key_6);
        QTRY_VERIFY(item(window->contentItem(), "showTides"));
        QTest::qWait(150);
        QVERIFY(service.asked.filter("/marine").isEmpty());
        QMetaObject::invokeMethod(item(window->contentItem(), "showTides"), "clicked");
        QTRY_VERIFY(!tides.tides().isEmpty());
        QTRY_VERIFY(item(window->contentItem(), "tideNow")->property("text").toString().contains("water"));
        const auto write_ = [&](const char *field, const char *text) {
            item(window->contentItem(), field)->forceActiveFocus();
            for (const char *c = text; *c; ++c)
                QTest::keyClick(window, *c);
        };
        write_("seasonName", "Pike 5q");
        write_("seasonFrom", "2020-01-01");
        write_("seasonTo", "2020-02-30");
        QTest::keyClick(window, Qt::Key_Return);
        QVERIFY(item(window->contentItem(), "seasonWrong")->isVisible());
        QTest::keyClick(window, Qt::Key_Backspace);
        QTest::keyClick(window, Qt::Key_Backspace);
        write_("seasonTo", "20");
        QTest::keyClick(window, Qt::Key_Return);
        QTRY_COMPARE(outdoors.seasons().size(), 1);
        QCOMPARE(outdoors.seasons()[0].toMap()["name"].toString(), QString("Pike 5q"));
        QTRY_COMPARE(item(window->contentItem(), "season.0")->property("text").toString(), QString("Closed"));
        QTest::keyClick(window, Qt::Key_7);
        QTRY_VERIFY(item(window->contentItem(), "legalLight"));
        QVERIFY(!item(window->contentItem(), "seasonName") || outdoors.seasons().size() == 1);
        const QString light = item(window->contentItem(), "legalLight")->property("text").toString();
        outdoors.setLate(false);
        QVERIFY(item(window->contentItem(), "legalLight")->property("text").toString() != light);
        look.setHunting(false);
        QTRY_VERIFY(!item(window->contentItem(), "page.hunting")->isVisible());
        look.setHunting(true);
        QTest::keyClick(window, Qt::Key_0);

        QVERIFY(!item(window->contentItem(), "nextHours"));

        // Pick the second deck from the keyboard and put it in use.
        auto *name = item(window->contentItem(), "deckName");
        QVERIFY(name);
        QCOMPARE(name->property("text").toString(), QString("Rider-Waite-Smith"));
        QTest::keyClick(window, Qt::Key_Down);
        QCOMPARE(name->property("text").toString(), QString("Second"));
        QCOMPARE(backend.deck(), QString("rider-waite-smith"));
#ifndef Q_OS_WIN
        QTest::keyClick(window, Qt::Key_U);
        QTRY_COMPARE(backend.deck(), QString("second"));
        QCOMPARE(item(window->contentItem(), "useDeck")->property("enabled").toBool(), false);
        click("reversals");
        QTRY_COMPARE(setting("tarot", "reversals").toBool(), false);
#endif

        // Large cards, round the end of the deck and back.
        auto *large = item(window->contentItem(), "largeCard");
        QTest::keyClick(window, Qt::Key_L);
        QVERIFY(large->isVisible());
        QCOMPARE(item(large, "cardName")->property("text").toString(), QString("The Fool"));
        QCOMPARE(item(large, "keywords.up")->property("text").toString(), QString("A leap"));
        QVERIFY(item(large, "aboutCard")->property("text").toString().contains("cliff"));
        QTest::qWait(50);
        click("chip.element");
        QTRY_VERIFY(info->property("opened").toBool());
        QTest::keyClick(window, Qt::Key_Escape);
        QTRY_VERIFY(!info->property("visible").toBool());
        QVERIFY(large->isVisible());
        QTest::keyClick(window, Qt::Key_Left);
        QTest::keyClick(window, Qt::Key_Escape);
        QVERIFY(!large->isVisible());

        // Add the user and a friend by typing, then compare the two.
        click("page.charts");
        QTRY_VERIFY(item(window->contentItem(), "addYou"));
        const auto type = [&](const char *field, const char *text) {
            auto *target = item(window->contentItem(), field);
            QVERIFY2(target, field);
            target->forceActiveFocus();
            QMetaObject::invokeMethod(target, "clear");
            for (const char *c = text; *c; ++c)
                QTest::keyClick(window, *c);
        };
        const auto fill = [&](const char *name, const char *date, const char *time, const char *town) {
            QTRY_VERIFY(item(window->contentItem(), "personTown"));
            if (*name)
                type("personName", name);
            type("personDate", date);
            type("personTime", time);
            type("personTown", town);
            QTRY_VERIFY(item(window->contentItem(), "townMatch.0"));
            QTest::qWait(50);
            click("townMatch.0");
            QTest::qWait(50);
            click("savePerson");
            QTRY_VERIFY(!item(window->contentItem(), "personTown"));
        };
        QTest::qWait(50);
        click("addYou");
        fill("", "1990-04-01", "14:30", "testby");
        QCOMPARE(charts.people().size(), 1);
        QTRY_VERIFY(item(window->contentItem(), "chartWheel"));
        QCOMPARE(item(window->contentItem(), "place.Sun")->property("text").toString(), QString("Aries"));
        click("addPerson");
        fill("Quinn 4", "1985-11-20", "", "newtown");
        QCOMPARE(item(window->contentItem(), "personTitle")->property("text").toString(), QString("Quinn 4"));
        QCOMPARE(item(window->contentItem(), "place.Sun")->property("text").toString(), QString("Scorpio"));
        QTest::keyClick(window, Qt::Key_C);
        QTRY_VERIFY(item(window->contentItem(), "pairWheel"));
        QVERIFY(item(window->contentItem(), "level.spark")->property("value").toInt() > 0);
        QCOMPARE(item(window->contentItem(), "level.feeling")->property("value").toInt(), 0);
        QVERIFY(item(window->contentItem(), "sunPair")->property("text").toString().contains("Fire and water"));
        QCOMPARE(item(window->contentItem(), "compareWith")->property("currentText").toString(), QString("You"));
        QTest::keyClick(window, Qt::Key_C);
        QTest::keyClick(window, Qt::Key_Up);
        QCOMPARE(item(window->contentItem(), "personTitle")->property("text").toString(), QString("You"));
        QTest::keyClick(window, Qt::Key_Down);
        QCOMPARE(item(window->contentItem(), "personTitle")->property("text").toString(), QString("Quinn 4"));
        QTest::qWait(50);
        click("removePerson");
        QTest::qWait(50);
        click("reallyRemove");
        QTRY_COMPARE(charts.people().size(), 1);

        // The day's horoscope, with or without a bar.
        click("page.horoscope");
        QTRY_VERIFY(item(window->contentItem(), "dayReading") && item(window->contentItem(), "dayReading")->isVisible());
        QCOMPARE(item(window->contentItem(), "dayReading")->property("text").toString(), QString("A test day."));
#ifdef Q_OS_WIN
        QVERIFY(!item(window->contentItem(), "wheel")->isVisible());
#else
        QTRY_VERIFY(item(window->contentItem(), "wheel")->isVisible());
        click("wheelColors.elements");
        QTRY_COMPARE(setting("horoscope", "wheelColors").toString(), QString("elements"));
        QTRY_VERIFY(item(window->contentItem(), "wheel")->property("elementColors").toBool());
        click("lines");
        QTRY_COMPARE(setting("horoscope", "lines").toBool(), false);
#endif
        // The card of the day is turned over once, and stays so.
        click("page.tarot");
        auto *dayName = item(window->contentItem(), "dayCardName");
        QTRY_VERIFY(dayName && dayName->isVisible());
        QCOMPARE(dayName->property("text").toString(), QString("Your card is waiting"));
        QTest::qWait(50);
        click("dayCard");
        QTRY_VERIFY(dayName->property("text").toString() != "Your card is waiting");
        QVERIFY(look.turnedDay() > 20000);
        // Looking through another deck leaves the day's card in the words of its own.
        auto *tarotPage = dayName->parentItem();
        while (tarotPage && !tarotPage->property("looking").isValid())
            tarotPage = tarotPage->parentItem();
        QVERIFY(tarotPage);
        const QString deckInUse = backend.deck();
        const bool second = deckInUse == "second";
        tarotPage->setProperty("looking", second ? "rider-waite-smith" : "second");
        QTest::qWait(50);
        QVERIFY(item(window->contentItem(), "dayCardAsk"));
        QCOMPARE(item(window->contentItem(), "dayCardAsk")->property("text").toString() == "Second asks.", second);
        click("dayCard");
        QCOMPARE(tarotPage->property("looking").toString(), deckInUse);
        QTRY_VERIFY(tarotPage->property("large").toInt() >= 0);
        QTest::keyClick(window, Qt::Key_L);
        QTRY_COMPARE(tarotPage->property("large").toInt(), -1);

        // The map comes without asking anybody, moves by key, and the rain only when wanted.
        const auto quiet = service.asked.filter(QRegularExpression("weather-maps|/v2/")).size();
        click("page.map");
        QTRY_VERIFY(item(window->contentItem(), "rainMap") && item(window->contentItem(), "rainMap")->isVisible());
        auto *rainMap = item(window->contentItem(), "rainMap");
        const double close = rainMap->property("zoom").toDouble(), east = rainMap->property("longitude").toDouble();
        QTest::keyClick(window, Qt::Key_Plus);
        QCOMPARE(rainMap->property("zoom").toDouble(), close + 0.5);
        QTest::keyClick(window, Qt::Key_Right);
        QVERIFY(rainMap->property("longitude").toDouble() > east);
        QTest::keyClick(window, Qt::Key_V);
        QCOMPARE(look.mapKind(), QString("metro"));
        QTest::keyClick(window, Qt::Key_V);
        QTest::keyClick(window, Qt::Key_H);
        QCOMPARE(rainMap->property("longitude").toDouble(), east);
        if (!weather.radar()->enabled()) {
            QTest::qWait(500);
            QCOMPARE(service.asked.filter(QRegularExpression("weather-maps|/v2/")).size(), quiet);
            click("turnOnRadar");
            QTRY_VERIFY(weather.radar()->enabled());
        }
        QTRY_VERIFY_WITH_TIMEOUT(!weather.radar()->frames().isEmpty() && !weather.radar()->beyond().isEmpty(), 8000);
        // Another unit doesn't move the map, and picking the same town again brings the rain back.
        QTest::keyClick(window, Qt::Key_Right);
        const double moved = rainMap->property("longitude").toDouble();
        QVERIFY(moved > east);
        weather.setImperial(!weather.imperial());
        weather.setImperial(!weather.imperial());
        QCOMPARE(rainMap->property("longitude").toDouble(), moved);
        weather.choose(weather.place());
        QVERIFY(weather.radar()->viewing());
        QTRY_VERIFY_WITH_TIMEOUT(!weather.radar()->frames().isEmpty(), 8000);
        QCOMPARE(rainMap->property("longitude").toDouble(), moved);
        // As close as a town and its surroundings, and no closer.
        for (int i = 0; i < 20; ++i)
            QTest::keyClick(window, Qt::Key_Plus);
        QCOMPARE(rainMap->property("zoom").toDouble(), 11.0);
        // A map that grows is never further out than it may be.
        rainMap->setProperty("zoom", rainMap->property("least"));
        const QSize was = window->size();
        window->resize(was.width() + 900, was.height() + 700);
        QTRY_VERIFY(rainMap->width() > was.width());
        QVERIFY(rainMap->property("zoom").toDouble() >= rainMap->property("least").toDouble());
        window->resize(was);
        QTRY_VERIFY(rainMap->width() < was.width());
        QTest::keyClick(window, Qt::Key_H);

        // From one map to the other and back, the radar stays on, and goes off with the last of them.
        click("page.weather");
        QTRY_VERIFY(!rainMap->isVisible());
        QTest::qWait(50);
        QVERIFY(weather.radar()->viewing());
        click("page.map");
        QTRY_VERIFY(rainMap->isVisible());
        QTest::qWait(50);
        QVERIFY(weather.radar()->viewing());

        click("page.moon");
        QTRY_VERIFY(!weather.radar()->viewing());
        QTRY_VERIFY(item(window->contentItem(), "moon")->isVisible());
        QMetaObject::invokeMethod(item(window->contentItem(), "hemisphere.south"), "clicked");
        QTRY_COMPARE(setting("moon", "hemisphere").toString(), QString("south"));
        QCOMPARE(backend.problem(), QString());

        // The sky needs a town; then the night can be moved and the stars asked.
        QTest::keyClick(window, Qt::Key_9);
        QTRY_VERIFY(item(window->contentItem(), "sky"));
        auto *dome = item(window->contentItem(), "skyDome");
        auto *finder = item(window->contentItem(), "finder");
        auto *target = item(window->contentItem(), "target");
        QTRY_VERIFY(dome && dome->isVisible());
        QVERIFY(!item(window->contentItem(), "sky")->isVisible());
        window->showMinimized();
        QTRY_VERIFY(!dome->property("movingAllowed").toBool());
        window->showNormal();
        window->requestActivate();
        QTRY_VERIFY(dome->property("movingAllowed").toBool());
        QTest::keyClick(window, Qt::Key_E);
        QTest::keyClick(window, Qt::Key_Up, Qt::ShiftModifier);
        QCOMPARE(dome->property("heading").toDouble(), 90.0);
        QTest::keyClick(window, Qt::Key_Right, Qt::ShiftModifier);
        QCOMPARE(dome->property("heading").toDouble(), 100.0);
        QCOMPARE(dome->property("up").toDouble(), 38.0);
        QTest::keyClick(window, Qt::Key_Equal);
        QCOMPARE(dome->property("field").toDouble(), 80.0);
        QTest::keyClick(window, Qt::Key_Minus);
        QCOMPARE(dome->property("field").toDouble(), 100.0);

        auto *hour = item(window->contentItem(), "hour");
        const double beforeSearch = hour->property("value").toDouble();
        // Letters, digits and arrows belong to the field while it has focus.
        type("finder", "ven9f");
        QTest::keyClick(window, Qt::Key_Left);
        QTest::keyClick(window, Qt::Key_Up);
        QCOMPARE(finder->property("text").toString(), QString("ven9f"));
        QCOMPARE(finder->property("cursorPosition").toInt(), 4);
        QCOMPARE(hour->property("value").toDouble(), beforeSearch);
        QCOMPARE(dome->property("heading").toDouble(), 100.0);
        QVERIFY(dome->isVisible());
        QTest::keyClick(window, Qt::Key_Return);
        QVERIFY(finder->property("missed").toBool());
        QVERIFY(!target->isVisible());
        QTest::keyClick(window, Qt::Key_Escape);
        QVERIFY(!finder->hasActiveFocus());

        type("finder", "canopus");
        QTest::keyClick(window, Qt::Key_Return);
        QTRY_VERIFY(target->isVisible());
        QCOMPARE(item(window->contentItem(), "targetName")->property("text").toString(), QString("Canopus"));
        QVERIFY(item(window->contentItem(), "targetTurn")->property("text").toString().contains("Never rises"));
        type("finder", "mars");
        QTest::keyClick(window, Qt::Key_Return);
        QTRY_COMPARE(item(window->contentItem(), "targetName")->property("text").toString(), QString("Mars"));
        const auto onTarget = [&] {
            const auto at = dome->property("targetAt").value<QJSValue>().toVariant().toMap();
            return !at.isEmpty() && qAbs(dome->property("heading").toDouble() - at.value("way").toDouble()) < 0.001;
        };
        QTRY_VERIFY(onTarget());
        const bool late = beforeSearch > hour->property("to").toDouble() - 3600000;
        QTest::keyClick(window, late ? Qt::Key_Left : Qt::Key_Right);
        QVERIFY(hour->property("value").toDouble() != beforeSearch);
        QTRY_VERIFY(onTarget());
        QTest::keyClick(window, late ? Qt::Key_Right : Qt::Key_Left);
        QTest::keyClick(window, Qt::Key_Up, Qt::ShiftModifier);
        QVERIFY(!dome->property("following").toBool());
        click("targetClose");
        QTRY_VERIFY(!target->isVisible());

        // The whole screen and back, by key and by leaving for the circle.
        auto *side = item(window->contentItem(), "page.sky");
        QTest::keyClick(window, Qt::Key_M);
        QTRY_VERIFY(!side->isVisible());
        QTRY_COMPARE(window->visibility(), QWindow::FullScreen);
        QTRY_COMPARE(dome->width(), double(window->width()));
        QTest::keyClick(window, Qt::Key_Escape);
        QTRY_VERIFY(side->isVisible());
        QTRY_VERIFY(window->visibility() != QWindow::FullScreen);
        QTest::keyClick(window, Qt::Key_V);
        QVERIFY(!look.skyDome());
        QVERIFY(!dome->isVisible());
        QTRY_VERIFY(item(window->contentItem(), "sky")->isVisible());
        auto *time = item(window->contentItem(), "skyTime");
        QTRY_VERIFY(!time->property("text").toString().isEmpty());
        QTest::qWait(150);
        const QString first = time->property("text").toString();
        QTest::keyClick(window, Qt::Key_Down);
        QTRY_VERIFY(time->property("text").toString() != first);
        QTest::keyClick(window, Qt::Key_Up);
        QTRY_COMPARE(time->property("text").toString(), first);
        QTRY_VERIFY(!item(window->contentItem(), "chartOfSky")->property("spots").toList().isEmpty());
        auto *sky = item(window->contentItem(), "sky");
        const auto centre = sky->mapToScene(QPointF(sky->width() / 2, sky->height() / 2)).toPoint();
        QTest::mousePress(window, Qt::LeftButton, {}, centre + QPoint(0, 60));
        QTest::mouseMove(window, centre + QPoint(60, 0));
        QTest::mouseRelease(window, Qt::LeftButton, {}, centre + QPoint(60, 0));
        // Mouse positions round to whole pixels on either side of the centre.
        QVERIFY(qAbs(dome->property("sky").value<QObject *>()->property("facing").toDouble() - 90) < 2);
        QTest::qWait(100);
        const QVariantMap spot = item(window->contentItem(), "chartOfSky")->property("spots").toList().last().toMap();
        QTest::mouseClick(window, Qt::LeftButton, {}, sky->mapToScene(QPointF(spot.value("x").toDouble(), spot.value("y").toDouble())).toPoint());
        QTRY_VERIFY(info->property("opened").toBool());
        QVERIFY(!window->findChild<QQuickItem *>("toDictionary")->isVisible());
        QTest::keyClick(window, Qt::Key_Escape);
        QTRY_VERIFY(!info->property("visible").toBool());

        // The animals about, one of them, and one of the sayings.
        QTest::keyClick(window, Qt::Key_5);
        QTRY_VERIFY(item(window->contentItem(), "lookAround")->isVisible());
        QTest::qWait(150);
        click("lookAround");
        QTRY_VERIFY(wildlife.on());
        QTRY_VERIFY(item(window->contentItem(), "bird.0"));
        QTRY_VERIFY(!wildlife.busy());
        QTest::qWait(100);
        const auto beforePhoto = network.sent.size();
        click("bird.0");
        QTRY_VERIFY(info->property("entry").toMap().value("text").toString().startsWith("The test gull"));
        QTRY_VERIFY(info->property("opened").toBool());
        auto *explained = window->findChild<QQuickItem *>("explained");
        QVERIFY(explained);
        QTRY_COMPARE(item(explained, "photoCredit")->property("text").toString(), "Test & <credit>");
        QCOMPARE(network.sent.size(), beforePhoto + 1);
        QCOMPARE(network.sent.last().url().host(), "static.inaturalist.org");
        QTest::keyClick(window, Qt::Key_Escape);
        QTRY_VERIFY(!info->property("visible").toBool());

        click("bird.1");
        QTRY_VERIFY(info->property("opened").toBool());
        QTRY_VERIFY(!wildlife.busy());
        QVERIFY(item(explained, "photoCredit")->property("text").toString().isEmpty());
        QCOMPARE(item(explained, "entryPhoto")->property("status").toInt(), 0);
        QCOMPARE(network.sent.size(), beforePhoto + 1);
        QTest::keyClick(window, Qt::Key_Escape);
        QTRY_VERIFY(!info->property("visible").toBool());

        // The sidebar down to its pictures, and back.
        auto *tab = item(window->contentItem(), "page.sky");
        const double wide = tab->width();
        QTest::keyClick(window, Qt::Key_B);
        QTRY_VERIFY(tab->width() < 50);
        click("page.moon");
        QTRY_VERIFY(item(window->contentItem(), "moon")->isVisible());
        click("fold");
        QTRY_COMPARE(tab->width(), wide);

        // Another theme, a color off the wheel, a code, and a font.
        QTest::keyClick(window, Qt::Key_Comma);
        QTRY_VERIFY(item(window->contentItem(), "theme.pale-moon"));
        QTest::qWait(100);
        // The themes are below what to show, so scroll there.
#ifdef Q_OS_WIN
        click("ownWheelColors.elements");
        QTRY_COMPARE(setting("horoscope", "wheelColors").toString(), QString("elements"));
#endif
        auto *sample = item(window->contentItem(), "theme.pale-moon");
        QQuickItem *settings = sample;
        while (settings && !settings->property("contentY").isValid())
            settings = settings->parentItem();
        QVERIFY(settings);
        settings->setProperty("contentY", sample->mapToItem(settings, QPointF()).y() - 100);
        click("theme.pale-moon");
        QTRY_COMPARE(theme.accent(), QColor("#aa0000"));
        auto *disk = item(window->contentItem(), "disk");
        QVERIFY(disk);
        QTest::mouseClick(window, Qt::LeftButton, {}, disk->mapToScene(QPointF(disk->width() - 3, disk->height() / 2)).toPoint());
        QTRY_VERIFY(theme.accent().red() > 150 && theme.accent().green() < 20);
        QVERIFY(theme.accent() != QColor("#aa0000"));
        click("role.background");
        click("hex");
        QTest::keyClick(window, Qt::Key_A, Qt::ControlModifier);
        for (const char c : {'1', '0', '1', '0', '2', '0'})
            QTest::keyClick(window, c);
        QTest::keyClick(window, Qt::Key_Return);
        QTRY_COMPARE(theme.background(), QColor("#101020"));
        QTRY_VERIFY(item(window->contentItem(), "faint")->isVisible());
        settings->setProperty("contentY", 0);
        click("resetLook");
        QTRY_COMPARE(theme.accent(), QColor("#FFD60A"));
        look.setTextFont("Literata");
        look.setTitleFont("IM FELL English");
        QCOMPARE(sabbat->property("font").value<QFont>().family(), QString("IM FELL English"));

        auto *help = window->findChild<QObject *>("help");
        QTest::keyClick(window, '?');
        QTRY_VERIFY(help->property("opened").toBool());
        // A Material popup animates out: `opened` drops at once, `visible` after.
        QTest::keyClick(window, Qt::Key_Escape);
        QTRY_VERIFY(!help->property("visible").toBool());

#if QT_VERSION < QT_VERSION_CHECK(6, 9, 0)
        // Older Qt says this of layouts that come out the same as on newer Qt, where
        // any such message still fails this test.
        warnings.removeIf([](const QString &line) { return line.contains("polish loop"); });
#endif
        QVERIFY2(warnings.isEmpty(), qPrintable(warnings.join('\n')));
        QCoreApplication::removeTranslator(&translator);
    }
};

ALMANAC_PART("window", WindowTests)
#include "window_tests.moc"
