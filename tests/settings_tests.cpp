// Styles, color themes and what is shown.

#include "support/desktop.h"

#include "settings/look.h"
#include "settings/theme.h"

#include <QDir>
#include <QFile>
#include <QLocalServer>
#include <QLocalSocket>
#include <QTemporaryDir>

class SettingsTests : public QObject {
    Q_OBJECT

private slots:
    void lookLaysColorsOverATheme() {
        QTemporaryDir dir;
        const auto theme = [&](const QString &folder, const char *text) {
            QDir().mkpath(dir.path() + folder);
            QVERIFY(write(dir.path() + folder + "/colors.toml", text));
        };
        const QByteArray desktop = "accent = \"#112233\"\nbackground = \"#000000\"\nforeground = \"#ffffff\"\nselection = \"#101010\"\n";
        theme("/desktop/theme", desktop.constData());
        theme("/themes/pale-moon", "accent = \"#aa0000\"\nbackground = \"#fafafa\"\nforeground = \"#202020\"\n");
        theme("/themes/broken", "nothing here");
        theme("/mine/pale-moon", "accent = \"#00aa00\"\nbackground = \"#fafafa\"\nforeground = \"#202020\"\n");
        const Look::Paths paths{dir.path() + "/config/look.json", {dir.path() + "/themes", dir.path() + "/mine"}};
        Theme shown(dir.path() + "/desktop");
        {
            Look look(&shown, paths);
            QVERIFY(look.skyDome());
            QVERIFY(!look.alwaysPictures());
            look.setAlwaysPictures(true);
            look.setSkyDome(false);
            QCOMPARE(look.themes().size(), 1);
            QCOMPARE(look.themes().first().toMap().value("name").toString(), QString("Pale Moon"));
            QCOMPARE(shown.accent(), QColor("#112233"));

            // The user's own theme stands in for Omarchy's of the same name.
            look.setTheme("pale-moon");
            QCOMPARE(shown.accent(), QColor("#00aa00"));
            QVERIFY(shown.light());
            QCOMPARE(shown.desktop().value("accent").value<QColor>(), QColor("#112233"));
            look.setTheme("../desktop/theme");
            QCOMPARE(look.theme(), QString("pale-moon"));

            // A dark background of one's own makes it a dark theme, surfaces and all.
            look.setColor("background", QColor("#101020"));
            look.setColor("red", QColor("#ffffff"));
            QVERIFY(!shown.light());
            QVERIFY(shown.contrast() < 1.5);
            look.setColor("foreground", QColor("#e0e0ff"));
            QVERIFY(shown.contrast() > 10);
            QVERIFY(shown.colors().value("selection").value<QColor>().lightness() < 80);
            look.setTextFont("Literata");
            look.setTitleFont("Comic Sans");
        }
        // Kept, even when it closes right after a change.
        Theme again(dir.path() + "/desktop");
        Look look(&again, paths);
        QVERIFY(!look.skyDome());
        QVERIFY(look.alwaysPictures());
        QCOMPARE(look.theme(), QString("pale-moon"));
        QCOMPARE(again.background(), QColor("#101020"));
        QCOMPARE(look.own().size(), 2);
        QCOMPARE(look.textFont(), QString("Literata"));
        QCOMPARE(look.titleFont(), QString("Manaspace"));
        look.clearColor("background");
        QCOMPARE(again.background(), QColor("#fafafa"));
        look.reset();
        QCOMPARE(again.accent(), QColor("#112233"));
        QCOMPARE(again.colors().value("selection").value<QColor>(), QColor("#101010"));

        // The desktop's file is as it was.
        QFile file(dir.path() + "/desktop/theme/colors.toml");
        QVERIFY(file.open(QIODevice::ReadOnly));
        QCOMPARE(file.readAll(), desktop);

        // A theme that has been removed leaves the desktop's.
        look.setTheme("pale-moon");
        QVERIFY(QDir(dir.path() + "/themes").removeRecursively() && QDir(dir.path() + "/mine").removeRecursively());
        Look gone(&again, paths);
        QCOMPARE(again.accent(), QColor("#112233"));
    }

    void stylesFontsAndContents() {
        QTemporaryDir dir;
        // Settings from before there was a calendar keep the wheel; new ones start without.
        for (const auto &[text, year] : {std::pair{"{\"zoom\":1}", "wheel"}, {"{\"year\":\"both\"}", "both"}, {"{\"year\":\"moon\"}", "calendar"}, {"", "calendar"}}) {
            Theme shown;
            QVERIFY(write(dir.path() + "/year.json", text));
            Look look(&shown, {dir.path() + "/year.json", {}});
            QCOMPARE(look.year(), QString(year));
            look.setYear("nonsense");
            QCOMPARE(look.year(), QString(year));
        }
        // Only somebody new gets the setup, and one closed halfway comes back.
        for (const auto &[text, known, started] : {std::tuple{"", false, false}, {"", true, true}, {"{\"zoom\":1}", false, true}, {"{\"started\":false}", true, false}}) {
            Theme theme;
            const Look::Paths fresh{dir.path() + "/start.json", {}};
            QFile::remove(fresh.settings);
            QVERIFY(!*text || write(fresh.settings, text));
            Look(&theme, fresh).meet(known);
            Look look(&theme, fresh);
            look.meet(true);
            QCOMPARE(look.started(), started);
            look.setStarted(true);
            QVERIFY(Look(&theme, fresh).started());
        }
        const Look::Paths paths{dir.path() + "/look.json", {}};
        Theme shown(dir.path());
        {
            // As an older version left it.
            QVERIFY(write(paths.settings, R"({"titleFont":"Manaspace","textFont":"Departure Mono","narrow":true})"));
            Look look(&shown, paths);
            QVERIFY(look.tarot() && look.astrology() && !look.linePictures());
            QCOMPARE(look.style(), QString("pixel"));
            for (const auto &title : Look::titleFonts())
                QVERIFY2(Look::textFonts().contains(Look::match(title)), qPrintable(title));
            // The text follows the title, until it is given a font of its own.
            look.setTitleFont("IM FELL English");
            QCOMPARE(look.textFont(), QString("Literata"));
            look.setTextFont("Lexend");
            look.setTitleFont("Inter");
            QCOMPARE(look.textFont(), QString("Lexend"));
            // A style brings its fonts only when the last style's were in use.
            look.setStyle("soft");
            QCOMPARE(look.titleFont(), QString("Inter"));
            look.reset();
            look.setStyle("paper");
            QCOMPARE(look.titleFont(), QString("IM FELL English"));
            QVERIFY(look.linePictures());
            look.setPictures("pixel");
            QVERIFY(!look.linePictures());
            look.setStyle("nonsense");
            look.setZoom(40);
            look.setZoom(1.2);
            look.setTarot(false);
        }
        Look again(&shown, paths);
        QCOMPARE(again.style(), QString("paper"));
        QCOMPARE(again.zoom(), 1.2);
        QVERIFY(!again.tarot() && again.astrology() && !again.linePictures());
        again.reset();
        QCOMPARE(again.style(), QString("pixel"));
        QVERIFY(!again.tarot());
    }

    void themeFallsBack() {
        QTemporaryDir dir;
        Theme theme(dir.path());
        QCOMPARE(theme.accent(), QColor("#FFD60A"));
        QCOMPARE(theme.accentForeground(), QColor("black"));
        QVERIFY(!theme.light());
        QCOMPARE(theme.radius(), 0);
    }

    void themeReadsThePalette() {
        QTemporaryDir dir;
        QVERIFY(QDir(dir.path()).mkpath("theme"));
        QVERIFY(write(dir.path() + "/theme/colors.toml", "mode = \"light\"\n"
                                                         "theme_type = \"dark\"\n"
                                                         "accent = \"#112233\"\n"
                                                         "bg = #fafafa # paper\n"
                                                         "foreground = '#202020'\n"
                                                         "color1 = \"#aa0000\"\n"));

        Theme theme(dir.path());
        QCOMPARE(theme.accent(), QColor("#112233"));
        QCOMPARE(theme.accentForeground(), QColor("white"));
        QCOMPARE(theme.background(), QColor("#fafafa"));
        QCOMPARE(theme.foreground(), QColor("#202020"));
        QCOMPARE(theme.colors().value("red").value<QColor>(), QColor("#aa0000"));
        QVERIFY(theme.light());
    }

#ifndef Q_OS_WIN
    void themeAsksHyprlandAgainOnlyWhenItReloads() {
        // The fake Hyprland lives outside the theme directory, whose changes
        // the Theme also follows.
        QTemporaryDir dir, hypr;
        const QString command = fakeHyprctl(hypr.path());
        QVERIFY(write(hypr.filePath("response.json"), "{\"int\":4}"));
        QLocalServer events;
        QVERIFY(events.listen(hypr.filePath("events.sock")));

        // Once on start, and once more when the event socket connects.
        Theme theme(dir.path(), nullptr, command, events.fullServerName());
        QTRY_VERIFY(events.hasPendingConnections());
        QLocalSocket *hyprland = events.nextPendingConnection();
        QTRY_COMPARE(lines(hypr.filePath("calls")), 2);
        QTRY_COMPARE(theme.radius(), 4);

        QVERIFY(write(hypr.filePath("response.json"), "{\"int\":10}"));
        QTest::qWait(300);
        QCOMPARE(lines(hypr.filePath("calls")), 2);
        // Events arrive in pieces; only a whole configreloaded line counts.
        hyprland->write("activewindow>>kitty,~\nconfigrel");
        hyprland->flush();
        QTest::qWait(100);
        QCOMPARE(lines(hypr.filePath("calls")), 2);
        hyprland->write("oaded>>\n");
        QTRY_COMPARE(theme.radius(), 10);
        QCOMPARE(lines(hypr.filePath("calls")), 3);
    }

    void themeReachesHyprlandOnceItListens() {
        QTemporaryDir dir, hypr;
        const QString command = fakeHyprctl(hypr.path());
        QVERIFY(write(hypr.filePath("response.json"), "{\"int\":4}"));
        Theme theme(dir.path(), nullptr, command, hypr.filePath("events.sock"));
        QTRY_COMPARE(theme.radius(), 4);

        QVERIFY(write(hypr.filePath("response.json"), "{\"int\":8}"));
        QLocalServer events;
        QVERIFY(events.listen(hypr.filePath("events.sock")));
        QTRY_VERIFY_WITH_TIMEOUT(events.hasPendingConnections(), 5000);
        QTRY_COMPARE(theme.radius(), 8);
    }
#endif
};

ALMANAC_PART("settings", SettingsTests)
#include "settings_tests.moc"
