#include "today/tv.h"

#include "app/backend.h"
#include "app/paths.h"
#include "app/translator.h"
#include "settings/look.h"
#include "settings/theme.h"
#include "weather/weather.h"

#include <QBuffer>
#include <QDateTime>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QFile>
#include <QGuiApplication>
#include <QImage>
#include <QLocale>
#include <QQmlComponent>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickWindow>
#include <QRegularExpression>
#include <QTimer>
#include <QtMath>

#include <cstdio>
#include <ctime>
#include <memory>

#include "app/jsonfile.h"

namespace {

// Tv.qml is laid out on a screen of this size, and drawn as much larger as it takes.
constexpr QSize Sheet(960, 540);
constexpr double Hour = 3600000;

bool fresh(const Weather &weather) {
    const double age = QDateTime::currentMSecsSinceEpoch() - weather.updated();
    return !weather.days().isEmpty() && age >= 0 && age < Hour;
}

// Whether a picture in there is still being read.
bool loading(const QQuickItem *item) {
    constexpr int Loading = 2; // Image.Loading and Loader.Loading
    if (item->inherits("QQuickImageBase") || item->inherits("QQuickLoader"))
        if (item->property("status").toInt() == Loading)
            return true;
    for (const QQuickItem *child : item->childItems())
        if (loading(child))
            return true;
    return false;
}

void pause(int ms) {
    QEventLoop loop;
    QTimer::singleShot(ms, &loop, &QEventLoop::quit);
    loop.exec();
}

int fail(const QString &message, int code = 1) {
    std::fprintf(stderr, "almanac: %s\n", qPrintable(message));
    return code;
}

} // namespace

bool Tv::asked(const QStringList &arguments) { return arguments.mid(1).contains("--tv"); }

Tv::Options Tv::read(const QStringList &arguments) {
    static const QRegularExpression shape("^(\\d{3,4})x(\\d{3,4})$");
    Options options;
    for (qsizetype i = 1; i < arguments.size(); i += 2) {
        const QString value = arguments.value(i + 1);
        if (value.isEmpty() || value.startsWith("--"))
            return options;
        if (arguments[i] == "--tv" && options.file.isEmpty()) {
            options.file = value;
        } else if (const auto size = shape.match(value); arguments[i] == "--size" && size.hasMatch()) {
            options.size = {size.captured(1).toInt(), size.captured(2).toInt()};
            if (options.size.width() < 320 || options.size.height() < 180)
                return options;
        } else {
            return options;
        }
    }
    options.understood = !options.file.isEmpty();
    return options;
}

void Tv::prepare(const Options &options) {
#ifndef Q_OS_WIN
    qputenv("QT_QPA_PLATFORM", "offscreen");
#endif
    if (qEnvironmentVariableIsEmpty("QT_QUICK_BACKEND"))
        qputenv("QT_QUICK_BACKEND", "software");
    // The desktop's own scaling would come on top of this one.
    for (const char *name : {"QT_SCREEN_SCALE_FACTORS", "QT_FONT_DPI", "QT_ENABLE_HIGHDPI_SCALING", "QT_SCALE_FACTOR_ROUNDING_POLICY", "QT_USE_PHYSICAL_DPI"})
        qunsetenv(name);
    const double scale = qMin(options.size.width() / double(Sheet.width()), options.size.height() / double(Sheet.height()));
    qputenv("QT_SCALE_FACTOR", QByteArray::number(scale, 'f', 6));
}

bool Tv::awaitForecast(Weather &weather, int longest) {
    weather.refresh();
    QEventLoop loop;
    QTimer end;
    end.setSingleShot(true);
    QObject::connect(&end, &QTimer::timeout, &loop, &QEventLoop::quit);
    // Queued, since one answer can lead straight on to the next question.
    const auto check = [&] { if (!weather.busy()) loop.quit(); };
    QObject::connect(&weather, &Weather::busyChanged, &loop, check, Qt::QueuedConnection);
    if (weather.busy()) {
        end.start(longest);
        loop.exec();
    }
    return fresh(weather);
}

bool Tv::reachesToday(const Weather &weather) {
    if (weather.days().isEmpty())
        return false;
    const double day = 24 * Hour, today = std::floor(weather.wall(QDateTime::currentMSecsSinceEpoch()) / day) * day;
    return weather.days().last().toMap()["date"].toDouble() >= today;
}

void Tv::followTownClock(const Weather &weather) {
#ifdef Q_OS_WIN
    Q_UNUSED(weather)
#else
    if (const QByteArray zone = weather.zone(); !zone.isEmpty()) {
        qputenv("TZ", zone);
        tzset();
    }
#endif
}

QString Tv::save(QQmlEngine &engine, const Options &options) {
    QQmlComponent page(&engine, QUrl("qrc:/Tv.qml"));
    const std::unique_ptr<QObject> made(page.create());
    auto *window = qobject_cast<QQuickWindow *>(made.get());
    if (!window)
        return page.errorString();
    // Rounded up, and cut to size below: a part of a point can't be asked for.
    const double scale = window->devicePixelRatio();
    window->resize(qCeil(options.size.width() / scale), qCeil(options.size.height() / scale));
    window->show();
    QElapsedTimer waited;
    waited.start();
    // The lines and the layout take a few rounds, and pictures come from another thread.
    do pause(150);
    while (loading(window->contentItem()) && waited.elapsed() < 10000);
    pause(150);
    const QImage image = window->grabWindow().copy(QRect({0, 0}, options.size));
    window->hide();
    QByteArray png;
    QBuffer buffer(&png);
    buffer.open(QIODevice::WriteOnly);
    if (image.isNull() || !image.save(&buffer, "PNG"))
        return tr("The picture could not be drawn.");
    return saveWhole(options.file, png) ? QString() : tr("Could not write %1.").arg(options.file);
}

int Tv::run(const Options &options) {
    Translator translator;
    QCoreApplication::installTranslator(&translator);
    if (!options.understood)
        return fail(tr("Use it like this: %1").arg("almanac --tv <file.png> [--size 1920x1080]"), 2);

    Weather weather;
    if (!weather.place().contains("name"))
        return fail(tr("No town is set in %1. Open Almanac, pick your town, and try again.").arg(Places::config() + "/place.json"));
    awaitForecast(weather);
    if (!reachesToday(weather))
        return fail(tr("Couldn't get a forecast, and there is no saved one for today."));
    followTownClock(weather);
    // Without a language the times would be written with seconds.
    if (QLocale().language() == QLocale::C)
        QLocale::setDefault(QLocale(QLocale::English, QLocale::codeToTerritory(weather.place()["country"].toString())));

    Theme theme;
    Look look(&theme);
    Backend backend;
    QQmlEngine engine;
    const std::pair<const char *, QObject *> parts[] = {{"translator", &translator}, {"theme", &theme}, {"look", &look}, {"backend", &backend}, {"weather", &weather}};
    for (const auto &[name, part] : parts)
        engine.rootContext()->setContextProperty(name, part);
    const QString problem = save(engine, options);
    return problem.isEmpty() ? 0 : fail(problem);
}
