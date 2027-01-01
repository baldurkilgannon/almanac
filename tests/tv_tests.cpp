// The picture for a television: `almanac --tv`.

#include "support/services.h"
#include "support/testing.h"

#include "app/backend.h"
#include "app/desktop.h"
#include "app/translator.h"
#include "settings/look.h"
#include "settings/theme.h"
#include "today/tv.h"
#include "weather/weather.h"

#include <QImage>
#include <QJsonArray>
#include <QQmlComponent>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQuickWindow>

#include <memory>

namespace {

double now() { return double(QDateTime::currentMSecsSinceEpoch()); }

// A town with a forecast saved `age` hours ago, in the files of Almanac's own.
void keep(const QString &settings, const QString &cache, double age, int firstDay = 0) {
    const double today = std::floor(now() / 86400000) * 86400000;
    QJsonArray days, hours;
    for (int i = firstDay; i < firstDay + 7; ++i)
        days << QJsonObject{{"date", today + i * 86400000.0}, {"code", 61}, {"high", 31 - i}, {"low", -12 + i}, {"rain", 24.5}, {"chance", 100}};
    for (int i = firstDay * 24; i < (firstDay + 7) * 24; ++i)
        hours << QJsonObject{{"time", today + i * 3600000.0}, {"temperature", i % 24 - 12}, {"code", 61}, {"chance", 100}, {"day", true}};
    QJsonArray months;
    for (int i = 0; i < 12; ++i)
        months << 12;
    QDir().mkpath(QFileInfo(settings).path());
    QDir().mkpath(QFileInfo(cache).path());
    write(settings, R"({"name":"Testby","country":"GB","latitude":51.5,"longitude":0.1,"zone":"UTC","imperial":true})");
    write(cache, QJsonDocument(QJsonObject{{"latitude", 51.5}, {"longitude", 0.1}, {"source", "Open-Meteo"}, {"zone", "UTC"}, {"now", QJsonObject{{"temperature", 9}, {"code", 61}, {"offset", 0}}},
        {"climate", QJsonObject{{"years", 20}, {"zone", "9a"}, {"warmth", months}, {"rain", months}}}, {"days", days}, {"hours", hours}, {"past", QJsonArray()}, {"updated", now() - age * 3600000}}).toJson());
}

// What Tv.qml shows, in folders of its own.
struct Screen {
    QTemporaryDir dir;
    FakeWeather service;
    std::unique_ptr<Translator> translator;
    std::unique_ptr<Theme> theme;
    std::unique_ptr<Look> look;
    std::unique_ptr<Backend> backend;
    std::unique_ptr<Weather> weather;
    QQmlEngine engine;
    QStringList warnings;

    explicit Screen(double age = 0, const QByteArray &settings = {}) {
        service.broken = true;
        keep(dir.path() + "/config/place.json", dir.path() + "/cache/weather.json", age);
        if (!settings.isEmpty())
            write(dir.path() + "/look.json", settings);
        translator = std::make_unique<Translator>(dir.path() + "/language");
        theme = std::make_unique<Theme>(dir.path());
        look = std::make_unique<Look>(theme.get(), Look::Paths{dir.path() + "/look.json", {bundled() + "/themes"}});
        backend = std::make_unique<Backend>(Backend::Paths{{}, {}, dir.path() + "/decks", {}, {}, dir.path() + "/options.json", bundled()});
        weather = std::make_unique<Weather>(service.paths(dir.path()));
        QObject::connect(&engine, &QQmlEngine::warnings, &engine, [this](const QList<QQmlError> &errors) {
            for (const auto &error : errors)
                warnings << error.toString();
        });
        const std::pair<const char *, QObject *> parts[] = {{"translator", translator.get()}, {"theme", theme.get()}, {"look", look.get()},
            {"backend", backend.get()}, {"weather", weather.get()}};
        for (const auto &[name, part] : parts)
            engine.rootContext()->setContextProperty(name, part);
    }
};

// Everything below `at` that shows words or can be pressed.
void each(QQuickItem *at, const std::function<void(QQuickItem *)> &look) {
    for (QQuickItem *child : at->childItems())
        if (child->isVisible()) {
            look(child);
            each(child, look);
        }
}

} // namespace

class TvTests : public QObject {
    Q_OBJECT

private slots:
    void onlyAFileAndASizeAreUnderstood() {
        const auto read = [](const QStringList &words) { return Tv::read(QStringList{"almanac"} + words); };
        QVERIFY(Tv::asked({"almanac", "--tv"}) && !Tv::asked({"almanac"}) && !Tv::asked({"almanac", "--size", "1920x1080"}));
        QVERIFY(read({"--tv", "a.png"}).understood);
        QCOMPARE(read({"--tv", "a.png"}).size, QSize(1920, 1080));
        QCOMPARE(read({"--size", "3840x2160", "--tv", "a b.png"}).size, QSize(3840, 2160));
        QCOMPARE(read({"--size", "3840x2160", "--tv", "a b.png"}).file, QString("a b.png"));
        for (const QStringList &words : QList<QStringList>{{"--tv"}, {"--tv", "--size", "1920x1080"}, {"--tv", "a.png", "--size"}, {"--tv", "a.png", "--size", "big"},
                 {"--tv", "a.png", "--size", "0x0"}, {"--tv", "a.png", "--size", "100x100"}, {"--tv", "a.png", "--size", "1920x1080x2"}, {"--tv", "a.png", "b.png"}, {"--tv", "a.png", "--tv", "b.png"}})
            QVERIFY2(!read(words).understood, qPrintable(words.join(' ')));
    }

    void aFreshForecastIsWaitedFor() {
        QTemporaryDir dir;
        FakeWeather service;
        keep(dir.path() + "/config/place.json", dir.path() + "/cache/weather.json", 5);
        {
            Weather weather(service.paths(dir.path()));
            QVERIFY(now() - weather.updated() > 4 * 3600000);
            QVERIFY(Tv::awaitForecast(weather));
            QVERIFY(now() - weather.updated() < 60000);
            QVERIFY(Tv::reachesToday(weather));
        }
        // One that is fresh already is not asked for again.
        const auto asked = service.asked.size();
        Weather again(service.paths(dir.path()));
        QVERIFY(Tv::awaitForecast(again));
        QCOMPARE(service.asked.size(), asked);
    }

    void theSavedForecastStandsIn() {
        QTemporaryDir dir;
        FakeWeather service;
        service.broken = true;
        keep(dir.path() + "/config/place.json", dir.path() + "/cache/weather.json", 5);
        Weather weather(service.paths(dir.path()));
        QVERIFY(!Tv::awaitForecast(weather));
        QVERIFY(!service.asked.isEmpty());
        QCOMPARE(qRound((now() - weather.updated()) / 3600000), 5);
        QVERIFY(Tv::reachesToday(weather));
        // One whose last day is over has nothing for today.
        QTemporaryDir older;
        keep(older.path() + "/config/place.json", older.path() + "/cache/weather.json", 300, -12);
        Weather over(service.paths(older.path()));
        QVERIFY(!Tv::awaitForecast(over));
        QVERIFY(!Tv::reachesToday(over));
        // A service that never answers is not waited for longer than said.
        QTcpServer silent;
        QVERIFY(silent.listen(QHostAddress::LocalHost));
        QTemporaryDir slow;
        keep(slow.path() + "/config/place.json", slow.path() + "/cache/weather.json", 5);
        auto paths = service.paths(slow.path());
        paths.testRoot = QString("http://127.0.0.1:%1").arg(silent.serverPort());
        Weather waiting(paths);
        QElapsedTimer time;
        time.start();
        QVERIFY(!Tv::awaitForecast(waiting, 300));
        // Qt's timers may be a twentieth early.
        const auto took = time.elapsed();
        QVERIFY2(took >= 270 && took < 5000, qPrintable(QString::number(took)));
    }

    void everythingFitsOnTheScreen() {
        // Every style with its own fonts, and the widest one, over a year of cards and festivals, north and south.
        for (const char *settings : {R"({"started":true})", R"({"started":true,"style":"paper","titleFont":"IM FELL English","textFont":"Literata"})",
                                     R"({"started":true,"style":"plain","titleFont":"Inter","textFont":"Inter"})", R"({"started":true,"style":"soft","titleFont":"Nunito","textFont":"Nunito"})",
                                     R"({"started":true,"titleFont":"Atkinson Hyperlegible","textFont":"Atkinson Hyperlegible"})"}) {
            Screen screen(30, settings);
            QQmlComponent page(&screen.engine, QUrl("qrc:/Tv.qml"));
            const std::unique_ptr<QObject> made(page.create());
            QVERIFY2(made, qPrintable(page.errorString()));
            auto *window = qobject_cast<QQuickWindow *>(made.get());
            QCOMPARE(window->size(), QSize(960, 540));
            window->show();
            QVERIFY(QTest::qWaitForWindowExposed(window));
            const QRectF safe(48 - 1, 27 - 1, 960 - 96 + 2, 540 - 54 + 2);
            const double start = window->property("minute").toDouble();
            const auto *week = item(window->contentItem(), "week");
            const double middle = week->mapRectToScene(QRectF(0, 0, week->width(), 1)).right();
            for (int day = 0; day < 366; day += 3) {
                window->setProperty("minute", start + day * 86400000.0);
                if (day == 183)
                    screen.backend->set("moon", "hemisphere", "south");
                QTest::qWait(1);
                QCoreApplication::sendPostedEvents(nullptr, QEvent::LayoutRequest);
                window->grabWindow();
                QStringList wrong;
                each(window->contentItem(), [&](QQuickItem *at) {
                    const QString text = at->property("text").toString();
                    if (QString(at->metaObject()->className()).startsWith("PixelButton"))
                        wrong << "a button: " + text;
                    if (text.isEmpty() || !at->property("font").isValid())
                        return;
                    const QRectF place = at->mapRectToScene(QRectF(0, 0, at->width(), at->height()));
                    if (!safe.contains(place) || at->property("truncated").toBool() || at->property("contentWidth").toDouble() > at->width() + 1)
                        wrong << QString("%1 (%2, %3, %4 by %5)").arg(text).arg(place.x()).arg(place.y()).arg(place.width()).arg(place.height());
                    // Nothing from one side reaches into the other.
                    if (place.left() < middle - 1 && place.right() > middle + 1)
                        wrong << "across: " + text;
                    if (at->property("font").value<QFont>().pixelSize() < 14)
                        wrong << "small: " + text;
                });
                const auto *tree = item(window->contentItem(), "tree");
                if (!tree || tree->height() < 100)
                    wrong << QString("the tree has %1").arg(tree ? tree->height() : 0);
                QVERIFY2(wrong.isEmpty(), qPrintable(QString("%1, day %2:\n").arg(settings).arg(day) + wrong.join('\n')));
            }
            QVERIFY2(screen.warnings.isEmpty(), qPrintable(screen.warnings.join('\n')));
        }
    }

    void itShowsTheCardWithoutTurningItOver() {
        Screen screen(5);
        QQmlComponent page(&screen.engine, QUrl("qrc:/Tv.qml"));
        const std::unique_ptr<QObject> made(page.create());
        QVERIFY2(made, qPrintable(page.errorString()));
        auto *window = qobject_cast<QQuickWindow *>(made.get());
        window->show();
        QVERIFY(QTest::qWaitForWindowExposed(window));
        const auto text = [&](const char *name) { auto *at = item(window->contentItem(), name); return at && at->isVisible() ? at->property("text").toString() : QString(); };
        QVERIFY(!text("dayCardNameSmall").isEmpty() && text("dayCardNameSmall") != "Your card is waiting");
        QVERIFY(!text("coming").isEmpty() && !text("today").isEmpty() && !text("phase").isEmpty() && !text("treeName").isEmpty());
        QCOMPARE(text("age"), QString("This forecast is 5 hours old"));
        for (const char *name : {"moon", "nextHours", "week", "tree", "yearWheel"})
            QVERIFY2(item(window->contentItem(), name) && item(window->contentItem(), name)->isVisible(), name);
        QVERIFY(!item(window->contentItem(), "setup"));
        // The desktop's card stays face down, and no settings are made.
        QCOMPARE(screen.look->turnedDay(), 0);
        QVERIFY(!screen.look->started());
        QVERIFY(!QFile::exists(screen.dir.path() + "/look.json"));
        // The horoscope is the window's alone, and without the card the tree has more room.
        const double before = item(window->contentItem(), "tree")->height();
        screen.look->setTarot(false);
        QTRY_VERIFY(item(window->contentItem(), "tree")->height() > before + 100);
        QVERIFY(text("dayCardNameSmall").isEmpty() && !item(window->contentItem(), "dayReadingSmall"));
    }

    void thePictureIsSavedWholeOrNotAtAll() {
        Screen screen;
        const QString file = screen.dir.path() + "/tv.png";
        QVERIFY(write(file, "the last one"));
        QCOMPARE(Tv::save(screen.engine, {file, {1366, 768}, true}), QString());
        const QImage image(file);
        QCOMPARE(image.size(), QSize(1366, 768));
        QCOMPARE(image.pixelColor(3, 764), screen.theme->background());
        // Nothing is left beside it.
        QCOMPARE(QDir(screen.dir.path()).entryList({"tv.png*"}, QDir::Files), QStringList{"tv.png"});
        QVERIFY(!Tv::save(screen.engine, {screen.dir.path() + "/nowhere/tv.png", {640, 360}, true}).isEmpty());
#ifndef Q_OS_WIN
        // A folder that can't be written to keeps the old one.
        const QString closed = screen.dir.path() + "/closed";
        QVERIFY(QDir().mkpath(closed) && write(closed + "/tv.png", "the last one"));
        QFile::setPermissions(closed, QFile::ReadOwner | QFile::ExeOwner);
        QFile::setPermissions(closed + "/tv.png", QFile::ReadOwner);
        const QString problem = Tv::save(screen.engine, {closed + "/tv.png", {640, 360}, true});
        QFile::setPermissions(closed, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
        QVERIFY(problem.contains("tv.png"));
        QFile old(closed + "/tv.png");
        QVERIFY(old.open(QIODevice::ReadOnly));
        QCOMPARE(old.readAll(), QByteArray("the last one"));
#endif
    }

    void theCommandSaysHowItWent() {
        // In a home of its own, where a fresh forecast leaves nothing to ask for.
        QTemporaryDir dir;
        const QList<QByteArray> names{"HOME", "APPDATA", "LOCALAPPDATA", "XDG_CONFIG_HOME", "XDG_CACHE_HOME", "XDG_DATA_HOME", "XDG_STATE_HOME", "TZ"};
        QList<QByteArray> before;
        for (const QByteArray &name : names)
            before << qgetenv(name);
        for (const QByteArray &name : names.mid(0, 7))
            qputenv(name, name == "HOME" ? dir.path().toUtf8() : (dir.path() + "/" + QString(name).toLower()).toUtf8());
        const auto back = qScopeGuard([&] {
            for (int i = 0; i < names.size(); ++i)
                before[i].isNull() ? qunsetenv(names[i]) : qputenv(names[i], before[i]);
        });
        const QString file = dir.path() + "/tv.png";
        QVERIFY(write(file, "the last one"));
        const auto same = [&] { QFile old(file); return old.open(QIODevice::ReadOnly) && old.readAll() == "the last one"; };
        QCOMPARE(Tv::run({}), 2);
        // No town: no setup, no picture, and nothing written.
        QCOMPARE(Tv::run({file, {640, 360}, true}), 1);
        QVERIFY(same() && !QFile::exists(Places::config() + "/look.json"));
        keep(Places::config() + "/place.json", Places::cache() + "/weather.json", 0.2);
        QCOMPARE(Tv::run({file, {640, 360}, true}), 0);
        QCOMPARE(QImage(file).size(), QSize(640, 360));
        QVERIFY(!QFile::exists(Places::config() + "/look.json"));
    }
};

ALMANAC_PART("tv", TvTests)
#include "tv_tests.moc"
