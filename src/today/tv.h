#pragma once

#include <QCoreApplication>
#include <QSize>
#include <QStringList>

class QQmlEngine;
class Weather;

// `almanac --tv <file.png>`: one screen for a display without a mouse or keyboard,
// saved as a picture. It opens no window on the desktop and changes no settings.
class Tv {
    Q_DECLARE_TR_FUNCTIONS(Tv)

public:
    struct Options {
        QString file;
        QSize size{1920, 1080};
        // False for anything but --tv with a file, and --size if wanted.
        bool understood = false;
    };
    static bool asked(const QStringList &arguments);
    static Options read(const QStringList &arguments);
    // Before the application is made: no screen, no graphics card, and everything
    // as large as the picture needs.
    static void prepare(const Options &options);

    // All of it. What goes wrong is said on stderr; 0 when the picture is saved.
    static int run(const Options &options);

    // Waits for a forecast less than an hour old, as long as one may still come. True if it did.
    static bool awaitForecast(Weather &weather, int longest = 20000);
    // Whether what there is, however old, still reaches today.
    static bool reachesToday(const Weather &weather);
    // A container's clock is often set to UTC, where the evening is already tomorrow.
    static void followTownClock(const Weather &weather);
    // Empty when the file is saved, or else what went wrong, with any old file as it was.
    // The engine has what Tv.qml uses in its context.
    static QString save(QQmlEngine &engine, const Options &options);
};
