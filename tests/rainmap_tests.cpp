// The world map and the radar over it.

#include "support/services.h"

#include "rainmap/radar.h"
#include "rainmap/worldmap.h"
#include "weather/weather.h"

#include <QElapsedTimer>
#include <QDir>
#include <QFile>
#include <QImage>
#include <QTemporaryDir>

class RainMapTests : public QObject {
    Q_OBJECT

private slots:
    void radarFinishesWhatItStarted() {
        QTemporaryDir dir;
        FakeWeather service;
        Radar radar;
        const auto paths = service.paths(dir.path());
        radar.setup(paths.settings, paths.cache, paths.testRoot);
        radar.setEnabled(true);
        const auto wanted = Radar::squares(55, 11, 7, 600, 400).size();
        radar.look(55, 11, 7, 600, 400);
        QTRY_VERIFY(service.asked.filter("/512/").size() >= 1);
        radar.leave();
        radar.look(55, 11, 7, 600, 400);
        QTRY_VERIFY_WITH_TIMEOUT(radar.beyond().size() == wanted && radar.frames().size() == 1 && radar.frames().first().toMap().value("whole").toBool(), 12000);
        QCOMPARE(service.asked.filter("weather-maps").size(), 1);
        // The map moved a little within the same squares asks for nothing.
        auto before = service.asked.size();
        radar.look(55.001, 11.001, 7, 600, 400);
        QTest::qWait(500);
        QCOMPARE(service.asked.size(), before);
        // The town is forgotten, and the squares that tell where it was.
        radar.forget();
        QVERIFY(QDir(dir.path() + "/cache/radar").entryList({"*.png"}).isEmpty());
        // One that fails is left alone for a while.
        QVERIFY(QDir(dir.path() + "/cache/radar").removeRecursively());
        service.broken = true;
        radar.look(40, -75, 7, 600, 400);
        QTRY_COMPARE(service.asked.filter("weather-maps").size(), 2);
        QTest::qWait(100);
        before = service.asked.size();
        for (int i = 0; i < 5; ++i) {
            QFile::remove(dir.path() + "/cache/radar/index.json");
            radar.leave();
            radar.look(40 + i, -75, 7, 600, 400);
        }
        QTest::qWait(600);
        QCOMPARE(service.asked.size(), before);
    }

    void radarOnlyWhenOnAndInView() {
        QTemporaryDir dir;
        FakeWeather service;
        Weather weather(service.paths(dir.path()));
        weather.choose({{"name", "Testby"}, {"latitude", 55}, {"longitude", 11}});
        QTRY_VERIFY(!weather.busy());
        service.asked.clear();
        auto *radar = weather.radar();
        radar->look(55, 11, 7, 600, 400);
        radar->leave();
        radar->setEnabled(true);
        QTest::qWait(500);
        QVERIFY(service.asked.isEmpty());
        // While the map moves nothing is asked for; then only for where it stopped.
        for (int i = 0; i < 5; ++i)
            radar->look(20 + 5 * i, 11, 7, 600, 400);
        QVERIFY(service.asked.isEmpty());
        radar->look(55, 11, 7, 600, 400);
        QTRY_VERIFY_WITH_TIMEOUT(!radar->busy() && !radar->frames().isEmpty() && radar->frames().first().toMap().value("whole").toBool(), 12000);
        const auto wanted = Radar::squares(55, 11, 7, 600, 400).size();
        QCOMPARE(service.asked.filter("weather-maps").size(), 1);
        QCOMPARE(service.asked.filter("/v2/radar/abc123/512/").size(), wanted);
        QCOMPARE(service.asked.filter("/v2/coverage/0/512/").size(), wanted);
        // Coming back within ten minutes asks for nothing.
        const auto before = service.asked.size();
        radar->leave();
        radar->look(55, 11, 7, 600, 400);
        QTest::qWait(500);
        QCOMPARE(service.asked.size(), before);
        radar->setEnabled(false);
        QVERIFY(radar->beyond().isEmpty());
    }

    void radarWaitsForTheMapToRest() {
        QTemporaryDir dir;
        FakeWeather service;
        const auto paths = service.paths(dir.path());
        Radar radar;
        radar.setup(paths.settings, paths.cache, paths.testRoot);
        radar.setEnabled(true);
        // The map moves on just as the list of pictures is asked for.
        QElapsedTimer since;
        qint64 rested = -1;
        connect(&service.server, &QTcpServer::newConnection, &radar, [&] {
            if (!since.isValid()) {
                radar.look(10, 100, 5, 800, 600);
                since.start();
            } else if (rested < 0)
                rested = since.elapsed();
        });
        radar.look(55, 12, 7, 800, 600);
        QTRY_VERIFY(rested >= 0);
        QVERIFY2(rested >= 350, qPrintable(QString::number(rested)));
        // And of the first view nothing is asked.
        QTRY_VERIFY(radar.frames().last().toMap()["whole"].toBool());
        QVERIFY(service.asked.filter("/512/6/").isEmpty());
    }
    void radarSquaresCoverTheMap() {
        for (const double zoom : {2.0, 3.4, 5.0, 6.5, 7.0, 8.2, 9.0}) {
            for (const QSize size : {QSize(300, 260), QSize(1000, 700), QSize(3400, 1900)}) {
                for (const QPointF at : {QPointF(36, -86.8), QPointF(-41, 179.9), QPointF(70, -179.9)}) {
                    const auto found = Radar::squares(at.x(), at.y(), zoom, size.width(), size.height());
                    QVERIFY(!found.isEmpty() && found.size() <= 12);
                    const int many = 1 << found.first().z;
                    const QPointF middle = WorldMap::flat(at.x(), at.y());
                    const double all = 256 * std::exp2(zoom);
                    for (const double x : {-0.499, 0.0, 0.499}) {
                        for (const double y : {-0.499, 0.0, 0.499}) {
                            const double u = middle.x() + x * size.width() / all, v = middle.y() + y * size.height() / all;
                            if (v < 0 || v >= 1)
                                continue;
                            QVERIFY(found.contains(Radar::Square{found.first().z, int((u - std::floor(u)) * many), int(v * many)}));
                        }
                    }
                    for (const auto &square : found)
                        QVERIFY(square.z >= 1 && square.z <= 7 && square.x >= 0 && square.x < many && square.y >= 0 && square.y < many);
                }
            }
        }
    }

    void worldMapShowsLandWaterAndRain() {
        QVERIFY(WorldMap::ready());
        const QPointF back = WorldMap::place(WorldMap::flat(55.7, 12.6).x(), WorldMap::flat(55.7, 12.6).y());
        QVERIFY(qAbs(back.x() - 12.6) < 1e-6 && qAbs(back.y() - 55.7) < 1e-6);
        for (const QString kind : {"terrain", "metro"}) {
            WorldMap::View view;
            view.kind = kind, view.size = {200, 160}, view.zoom = 6;
            const auto middle = [&](double latitude, double longitude) {
                view.latitude = latitude, view.longitude = longitude;
                return WorldMap::ground(view).pixelColor(100, 80);
            };
            const QColor sea = middle(30, -40);
            QCOMPARE(middle(43.5, -87), sea);       // Lake Michigan
            QCOMPARE(middle(-30, 179.99), sea);     // where the map meets itself
            QVERIFY(middle(38.5, -98) != sea);      // Kansas
            QVERIFY(middle(47, 8.5) != sea);        // Switzerland
            QVERIFY(middle(66.5, 179.9) != sea);    // Chukotka, across the same seam
            // Roads and borders over it, on nothing.
            view.latitude = 47, view.longitude = 8.5;
            const QImage lines = WorldMap::lines(view);
            int drawn = 0;
            for (int y = 0; y < lines.height(); ++y)
                for (int x = 0; x < lines.width(); ++x)
                    drawn += qAlpha(lines.pixel(x, y)) > 0;
            QVERIFY(drawn > 300 && drawn < 200 * 160 * 0.6);
        }
        // A square of rain lands where it belongs.
        QTemporaryDir dir;
        QImage tile(512, 512, QImage::Format_ARGB32);
        tile.fill(Qt::red);
        QVERIFY(tile.save(dir.filePath("rain.png")));
        WorldMap::View view;
        view.size = {400, 400}, view.zoom = 7, view.latitude = 55, view.longitude = 11;
        const QPointF spot = WorldMap::flat(55, 11) * 64;
        const QImage rain = WorldMap::squares(view, {QVariantMap{{"file", dir.filePath("rain.png")}, {"z", 6}, {"x", int(spot.x())}, {"y", int(spot.y())}}}, {});
        const int left = qRound(200 - (spot.x() - int(spot.x())) * 512), top = qRound(200 - (spot.y() - int(spot.y())) * 512);
        QVERIFY(qAlpha(rain.pixel(200, 200)) > 100);
        if (left > 2)
            QCOMPARE(qAlpha(rain.pixel(left - 3, 200)), 0);
        if (top > 2)
            QCOMPARE(qAlpha(rain.pixel(200, top - 3)), 0);
    }
};

ALMANAC_PART("rainmap", RainMapTests)
#include "rainmap_tests.moc"
