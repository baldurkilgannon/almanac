// almanac — the day, the year, the garden and the sky, with tarot and birth charts.

#include <QGuiApplication>
#ifdef Q_OS_WIN
#include <QApplication>
#endif
#include <QIcon>
#include <QKeySequence>
#include <QProcess>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QTimer>
#include <QUrl>

#include "app/backend.h"
#include "astrology/charts.h"
#include "ui/fonts.h"
#include "journal/journal.h"
#include "settings/look.h"
#include "dictionary/photos.h"
#include "app/reminders.h"
#include "settings/theme.h"
#include "today/tv.h"
#include "app/translator.h"
#include "outdoors/outdoors.h"
#include "outdoors/tides.h"
#include "weather/weather.h"
#include "animals/wildlife.h"

// `almanac --water`, which the daily timer runs: says which plants want water, by
// the forecast saved last. It asks nobody anything.
static QString whatToWater() {
    const Weather weather;
    return Journal().message(weather.past() + weather.days(), QDate::currentDate());
}

static int withoutWindow(int argc, char *argv[], bool stay) {
#ifdef Q_OS_WIN
    QApplication app(argc, argv);
    app.setQuitOnLastWindowClosed(false);
#else
    QCoreApplication app(argc, argv);
#endif
    app.setApplicationName("almanac");
    Translator translator;
    app.installTranslator(&translator);
    if (stay)
        return Reminders().wait(whatToWater);
    const QString message = whatToWater();
#ifdef Q_OS_WIN
    if (message.isEmpty()) return 0;
    if (!Reminders::notify(message)) return 1;
    QTimer::singleShot(15000, &app, &QCoreApplication::quit);
    return app.exec();
#else
    return message.isEmpty() ? 0 : QProcess::execute("notify-send", {"-a", "Almanac", "-i", "almanac", "--", "Almanac", message});
#endif
}

int main(int argc, char *argv[]) {
    if (argc == 2 && qstrcmp(argv[1], "--water") == 0)
        return withoutWindow(argc, argv, false);
    // `almanac --wait`: see Reminders.
    if (argc == 2 && qstrcmp(argv[1], "--wait") == 0)
        return withoutWindow(argc, argv, true);
    // `almanac --tv <file.png>`: see Tv.
    const QStringList arguments(argv, argv + argc);
    const bool tv = Tv::asked(arguments);
    if (tv)
        Tv::prepare(Tv::read(arguments));
    QGuiApplication app(argc, argv);
    app.setApplicationName("almanac");
    app.setApplicationVersion(ALMANAC_VERSION);

    // Matches the window to almanac.desktop, so the compositor (Wayland app_id)
    // and the launcher pick up the installed icon. The compiled-in copy covers
    // a run from build/, and needs qt6-svg's icon engine.
    // In a Flatpak both go by its id.
    const QString id = qEnvironmentVariable("FLATPAK_ID", "almanac");
    app.setDesktopFileName(id);
    app.setWindowIcon(QIcon::fromTheme(id, QIcon(":/almanac.svg")));

    QQuickStyle::setStyle("Material");
    loadFonts();
    if (tv)
        return Tv::run(Tv::read(app.arguments()));

    // Installed before anything is translated, and every qsTr() binding is
    // re-evaluated when the desktop's language changes.
    Translator translator;
    app.installTranslator(&translator);

    Theme theme;
    Look look(&theme);
    Backend backend;
    Weather weather;
    look.meet(weather.place().contains("name"));
    Wildlife wildlife(&weather);
    Tides tides(&weather);
    Reminders reminders;
    auto outdoorPaths = Outdoors::userPaths();
    auto journalPaths = Journal::userPaths();
    if (Reminders::needed()) {
        outdoorPaths.keeper = journalPaths.keeper = &reminders;
        reminders.start();
    }
    Outdoors outdoors(outdoorPaths);
    Journal journal(journalPaths);
    Charts charts;

    Photos photos;
    QQmlApplicationEngine engine;
    QObject::connect(&translator, &Translator::changed, &engine, &QQmlEngine::retranslate);
    engine.rootContext()->setContextProperty("translator", &translator);
    engine.rootContext()->setContextProperty("theme", &theme);
    engine.rootContext()->setContextProperty("look", &look);
    engine.rootContext()->setContextProperty("backend", &backend);
    engine.rootContext()->setContextProperty("weather", &weather);
    engine.rootContext()->setContextProperty("wildlife", &wildlife);
    engine.rootContext()->setContextProperty("photos", &photos);
    engine.rootContext()->setContextProperty("tides", &tides);
    engine.rootContext()->setContextProperty("outdoors", &outdoors);
    engine.rootContext()->setContextProperty("journal", &journal);
    engine.rootContext()->setContextProperty("charts", &charts);
    engine.load(QUrl("qrc:/Main.qml"));
    if (engine.rootObjects().isEmpty())
        return 1;

    // `omarchy agent look app` runs the app offscreen with these set, to see
    // the window without a display: size it to OMARCHY_LOOK_SIZE when given,
    // press the keys in OMARCHY_LOOK_KEYS through the window's Shortcuts,
    // save it once it has settled, and quit.
    if (const QString shot = qEnvironmentVariable("OMARCHY_LOOK_SCREENSHOT"); !shot.isEmpty()) {
        const QStringList size = qEnvironmentVariable("OMARCHY_LOOK_SIZE").split('x');
        if (auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().constFirst()); window && size.size() == 2)
            window->resize(size[0].toInt(), size[1].toInt());
        const QStringList keys = qEnvironmentVariable("OMARCHY_LOOK_KEYS").split(' ', Qt::SkipEmptyParts);
        for (int i = 0; i < keys.size(); ++i) {
            QTimer::singleShot(800 + i * 300, &app, [&engine, key = QKeySequence(keys[i])] {
                for (QObject *shortcut : engine.rootObjects().constFirst()->findChildren<QObject *>()) {
                    if (qstrcmp(shortcut->metaObject()->className(), "QQuickShortcut") == 0
                        && shortcut->property("enabled").toBool()
                        && QKeySequence(shortcut->property("sequence").toString()) == key) {
                        QMetaObject::invokeMethod(shortcut, "activated");
                        break;
                    }
                }
            });
        }
        const int delay = qEnvironmentVariableIsSet("OMARCHY_LOOK_DELAY_MS") ? qEnvironmentVariableIntValue("OMARCHY_LOOK_DELAY_MS") : 1500;
        QTimer::singleShot(800 + keys.size() * 300 + delay, &app, [&engine, shot] {
            if (auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().constFirst()))
                window->grabWindow().save(shot);
            QCoreApplication::quit();
        });
    }

    return app.exec();
}
