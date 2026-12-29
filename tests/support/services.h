#pragma once

#include "testing.h"

#include "animals/wildlife.h"
#include "astrology/charts.h"
#include "outdoors/tides.h"
#include "weather/weather.h"

#include <QBuffer>
#include <QDir>
#include <QImage>
#include <QNetworkAccessManager>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTimeZone>
#include <QUuid>

#ifdef Q_OS_WIN
#include <qt_windows.h>
#include <wincred.h>
#endif

// The horoscope's words: something for every house, and one key that isn't wanted.
inline QByteArray allHouses() {
    QJsonObject words{{"natal.Sun.aries", "You start things."}, {"tab.today", "no"}, {"houseLine", "Moon in your %1 house"}};
    for (int house = 1; house <= 12; ++house)
        for (int variant = 0; variant < 2; ++variant)
            words[QString("house.%1.%2.head").arg(house).arg(variant)] = "A test day.";
    return QJsonDocument(words).toJson();
}

// Open-Meteo, as far as Weather can tell: answers by path, and notes each request.
struct FakeWeather {
    QTcpServer server;
    QStringList asked;
    bool broken = false;
    QByteArray status = "200 OK";
    QByteArray extra;
#ifdef Q_OS_WIN
    const QString prefix = "AlmanacTest/" + QUuid::createUuid().toString() + "/";
    ~FakeWeather() {
        for (const char *source : {"OpenWeather", "Pirate Weather", "Open-Meteo"})
            CredDeleteW((prefix + source).toStdWString().c_str(), CRED_TYPE_GENERIC, 0);
    }
#endif
    FakeWeather() {
        server.listen(QHostAddress::LocalHost);
        QObject::connect(&server, &QTcpServer::newConnection, &server, [this] {
            QTcpSocket *socket = server.nextPendingConnection();
            QObject::connect(socket, &QTcpSocket::readyRead, socket, [this, socket] {
                const QString line = QString::fromUtf8(socket->readAll()).section(' ', 1, 1);
                asked << line;
                QByteArray body = broken ? QByteArray("<html>") : answer(line) + extra;
                QByteArray headers = status;
                if (line.startsWith("/api/rest_v1/page/summary/"))
                    body = R"({"thumbnail":{"source":"https://upload.wikimedia.org/photo"},"content_urls":{"desktop":{"page":"https://en.wikipedia.org/wiki/Bird"}}})";
                if (line.endsWith("/Tomato"))
                    body = R"({"thumbnail":{"source":"https://thumb.wikimedia.org/wikipedia/commons/thumb/test.jpg?utm_source=test"},"content_urls":{"desktop":{"page":"https://en.wikipedia.org/wiki/Tomato"}}})";
                if (line.endsWith("/Bad_link"))
                    body.replace("https://en.wikipedia.org/wiki/Bird", "https://example.invalid/wiki/Bird");
                if (line.endsWith("/No_picture"))
                    body = "{}";
                if (line == "/downgrade")
                    headers = "302 Found\r\nLocation: http://static.inaturalist.org/photo";
                if (line == "/redirect")
                    headers = "302 Found\r\nLocation: https://example.invalid/no";
                if (line == "/safe")
                    headers = "302 Found\r\nLocation: /photo";
                if (line == "/photo" || line == "/invalid" || line == "/large" || line == "/wikipedia/commons/thumb/test.jpg") {
                    headers += "\r\nContent-Type: image/png";
                    if (line != "/invalid") {
                        QImage image(1280, 600, QImage::Format_RGB32);
                        image.fill(Qt::darkCyan);
                        body.clear();
                        QBuffer buffer(&body);
                        buffer.open(QIODevice::WriteOnly);
                        image.save(&buffer, "PNG");
                        if (line == "/large")
                            body.append(3000001, ' ');
                    }
                }
                socket->write("HTTP/1.1 " + headers + "\r\nConnection: close\r\nContent-Length: " + QByteArray::number(body.size()) + "\r\n\r\n" + body);
                socket->disconnectFromHost();
            });
        });
    }
    static QByteArray answer(const QString &line) {
        if (line.contains("action=query"))
            return R"({"query":{"pages":{"1":{"title":"Q2","index":2,"entityterms":{"label":["Second"]}},"2":{"title":"Q1","index":1,"entityterms":{"label":["Ada Test"],"description":["<b>first</b>"]}},"3":{"title":"../x","index":3,"entityterms":{"label":["Bad"]}}}}})";
        if (line.contains("entity=Q1&"))
            return R"({"claims":{"P569":[{"rank":"normal","mainsnak":{"datavalue":{"value":{"time":"+1815-12-10T00:00:00Z","precision":11,"calendarmodel":"http://www.wikidata.org/entity/Q1985727"}}}}]}})";
        if (line.contains("entity=Q2&"))
            return QString(R"({"claims":{"P569":[{"rank":"normal","mainsnak":{"datavalue":{"value":{"time":"+%1-01-01T00:00:00Z","precision":11}}}}]}})").arg(QDate::currentDate().year() - 10).toUtf8();
        // This month five of the ten cranes of the year, and a hundred of a thousand gulls.
        if (line.startsWith("/wild/observations") && line.contains("iconic_taxa=Aves"))
            return line.contains("month=") ? R"({"results":[{"count":100,"taxon":{"id":7,"name":"Larus","preferred_common_name":"test gull","iconic_taxon_name":"Aves"}},{"count":5,"taxon":{"id":8,"name":"Grus","preferred_common_name":"Crane","iconic_taxon_name":"Aves"}},{"count":4,"taxon":{"id":9,"name":"Nameless"}}]})"
                                           : R"({"results":[{"count":1000,"taxon":{"id":7}},{"count":10,"taxon":{"id":8}}]})";
        if (line.startsWith("/wild/observations"))
            return R"({"results":[{"count":3,"taxon":{"id":11,"name":"Vulpes","preferred_common_name":"Red Fox","iconic_taxon_name":"Mammalia"}}]})";
        if (line.startsWith("/wild/taxa/8"))
            return R"({"results":[{"default_photo":{"medium_url":"https://static.inaturalist.org/photo","license_code":"","attribution":"Test"}}]})";
        if (line.startsWith("/wild/taxa/7"))
            return R"({"results":[{"default_photo":{"medium_url":"https://static.inaturalist.org/photo","license_code":"cc-by","attribution":"Test & <credit>"},"wikipedia_url":"http://en.wikipedia.org/wiki/Test_gull","wikipedia_summary":"The <b>test gull</b> is a bird &amp; lives by the sea in many countries of the world. It eats..."}]})";
        if (line.contains("bad-key"))
            return R"({"cod":401})";
        if (line.startsWith("/onecall"))
            return R"({"timezone":"America/New_York","timezone_offset":-18000,"current":{"dt":1767283200,"temp":3,"weather":[{"id":601,"icon":"13d"}]},"hourly":[{"dt":1767283200,"temp":3,"feels_like":-1,"dew_point":1.5,"clouds":80,"snow":{"1h":0.7},"pop":0.4,"wind_speed":10,"weather":[{"id":500,"icon":"10n"}]}],"daily":[{"dt":1767283200,"sunrise":1767270000,"temp":{"min":-2,"max":5},"rain":1.5,"weather":[{"id":804}]}]})";
        if (line.startsWith("/pirate/"))
            return R"({"timezone":"America/New_York","offset":-5,"currently":{"time":1767283200,"temperature":3,"icon":"rain"},"hourly":{"data":[{"time":1767283200,"temperature":3,"humidity":0.5,"apparentTemperature":-1,"dewPoint":1.5,"cloudCover":0.8,"precipIntensity":0.2,"icon":"partly-cloudy-night"}]},"daily":{"data":[{"time":1767243600,"temperatureMax":5,"temperatureMin":-2,"precipIntensity":0.5,"icon":"snow"}]}})";
        if (line.startsWith("/points/"))
            return R"({"properties":{"forecast":"https://api.weather.gov/daily","forecastHourly":"https://api.weather.gov/hourly","timeZone":"America/New_York"}})";
        if (line.startsWith("/daily"))
            return R"({"properties":{"periods":[{"startTime":"2026-01-01T06:00:00-05:00","isDaytime":true,"temperature":50,"temperatureUnit":"F","shortForecast":"Mostly Sunny"},{"startTime":"2026-01-01T18:00:00-05:00","isDaytime":false,"temperature":32,"temperatureUnit":"F","shortForecast":"Clear"}]}})";
        if (line.startsWith("/hourly"))
            return R"({"properties":{"periods":[{"startTime":"2026-01-01T11:00:00-05:00","isDaytime":true,"temperature":41,"temperatureUnit":"F","windSpeed":"5 to 10 mph","windDirection":"S","dewpoint":{"unitCode":"wmoUnit:degC","value":2.5},"shortForecast":"Light Rain"}]}})";
        if (line.startsWith("/public/weather-maps.json"))
            return QString(R"({"host":"https://tilecache.rainviewer.com","radar":{"past":[{"time":%1,"path":"/v2/radar/abc123"}]}})").arg(QDateTime::currentSecsSinceEpoch() - 600).toUtf8();
        if (line.startsWith("/v2/radar/") || line.startsWith("/v2/coverage/")) {
            QImage tile(512, 512, QImage::Format_ARGB32);
            tile.fill(Qt::blue);
            QByteArray bytes;
            QBuffer buffer(&bytes);
            tile.save(&buffer, "PNG");
            return bytes;
        }
        const QDate today = QDate::currentDate();
        if (line.startsWith("/noaa")) {
            // Six hours apart, from a day ago on.
            QStringList rows;
            const auto start = QDateTime::currentDateTimeUtc().addDays(-1);
            for (int i = 0; i < 40; ++i)
                rows << QString(R"({"t":"%1","v":"%2","type":"%3"})").arg(start.addSecs(i * 21600).toString("yyyy-MM-dd HH:mm"), i % 2 ? "1.5" : "-0.1", i % 2 ? "H" : "L");
            return ("{\"predictions\":[" + rows.join(',') + "]}").toUtf8();
        }
        if (line.startsWith("/marine")) {
            QStringList times, levels;
            for (int i = -24; i < 192; ++i) {
                times << today.startOfDay(QTimeZone::UTC).addSecs(i * 3600).toString("\"yyyy-MM-ddTHH:mm\"");
                levels << (line.contains("latitude=1.00") ? "null" : QString::number(std::sin(i * M_PI / 6), 'f', 4));
            }
            return ("{\"hourly\":{\"time\":[" + times.join(',') + "],\"sea_level_height_msl\":[" + levels.join(',') + "]}}").toUtf8();
        }
        if (line.startsWith("/search"))
            return R"({"results":[{"name":"Testby","admin1":"North","country":"Denmark","country_code":"DK","latitude":55.12345,"longitude":10.98765},{"name":"<b>Odd</b>","latitude":1,"longitude":2},{"name":"Nowhere"}]})";
        QStringList dates, lows, zeros;
        if (line.startsWith("/forecast")) {
            for (int i = -7; i < 7; ++i) {
                dates << '"' + today.addDays(i).toString(Qt::ISODate) + '"';
                lows << (i == 2 ? "-3.2" : "4");
                zeros << "2";
            }
            const QString z = zeros.join(',');
            QStringList times, warm, humid, press;
            for (int i = 0; i < 14 * 24; ++i) {
                times << '"' + today.addDays(i / 24 - 7).toString(Qt::ISODate) + QString("T%1:00\"").arg(i % 24, 2, 10, QChar('0'));
                warm << QString::number(i % 24);
                humid << (i % 2 ? "60" : "80");
                press << QString::number(1000 + i % 24);
            }
            const QString w = warm.join(',');
            return QString(R"({"current":{"time":"%1T12:00","temperature_2m":7.5,"weather_code":61},"daily":{"time":[%2],"weather_code":[%3],"temperature_2m_max":[%3],"temperature_2m_min":[%4],"precipitation_sum":[%3],"precipitation_probability_max":[%3],"wind_speed_10m_max":[%3],"wind_direction_10m_dominant":[%3],"sunrise":["%1T08:30"]},"hourly":{"time":[%5],"temperature_2m":[%6],"weather_code":[%6],"precipitation_probability":[%6],"relative_humidity_2m":[%7],"is_day":[%6],"pressure_msl":[%9],"cloud_cover":[%7],"precipitation":[%10],"dew_point_2m":[%6]},"utc_offset_seconds":%8})")
                .arg(today.toString(Qt::ISODate), dates.join(','), z, lows.join(','), times.join(','), w, humid.join(','), QString::number(QDateTime::currentDateTime().offsetFromUtc()), press.join(','), QStringList(times.size(), "2").join(',')).toUtf8();
        }
        // Two years with frost to 10 April and from 20 October.
        for (QDate d(2024, 1, 1); d.year() < 2026; d = d.addDays(1)) {
            dates << '"' + d.toString(Qt::ISODate) + '"';
            lows << (d <= QDate(d.year(), 4, 10) || d >= QDate(d.year(), 10, 20) ? "-9" : "8");
        }
        const QString mild = QStringList(lows.size(), "12").join(','), rain = QStringList(lows.size(), "2").join(',');
        return ("{\"daily\":{\"time\":[" + dates.join(',') + "],\"temperature_2m_min\":[" + lows.join(',') + "],\"temperature_2m_max\":[" + mild + "],\"precipitation_sum\":[" + rain + "]}}").toUtf8();
    }
    Charts::Paths chartPaths(const QString &dir) const {
        QDir().mkpath(dir + "/horoscope/data");
        QDir().mkpath(dir + "/horoscope/i18n");
        write(dir + "/horoscope/data/cities.tsv", "Europe/Copenhagen\tAmerica/New_York\ntestby\tTestby\t\tNorth\t\tDK\t55.5\t12.25\t0\nnewtown\tNewtown\t\tOhio\tOH\tUS\t40\t-75\t1\n");
        write(dir + "/horoscope/i18n/en.json", allHouses());
        return {dir + "/state/birth.json", dir + "/data/people.json", dir + "/horoscope", QString("http://127.0.0.1:%1/wiki").arg(server.serverPort())};
    }
    Tides::Paths tidePaths(const QString &dir) const {
        const QString root = QString("http://127.0.0.1:%1").arg(server.serverPort());
        return {dir + "/config/tides.json", dir + "/cache/tides.json", root + "/noaa", root + "/marine"};
    }
    Wildlife::Paths wildPaths(const QString &dir) const {
        return {dir + "/config/wildlife.json", dir + "/cache/wildlife.json", QString("http://127.0.0.1:%1/wild").arg(server.serverPort())};
    }
    Weather::Paths paths(const QString &dir) const {
        const QString root = QString("http://127.0.0.1:%1").arg(server.serverPort());
        Weather::Paths paths;
        paths.settings = dir + "/config/place.json";
        paths.cache = dir + "/cache/weather.json";
        paths.omarchyPlace = dir + "/omarchy.json";
        paths.testRoot = root;
        paths.state = dir + "/state";
#ifdef Q_OS_WIN
        paths.credentialPrefix = prefix;
#else
        paths.secretTool = dir + "/secret-tool";
#endif
        paths.locationTool = dir + "/location";
        paths.archiveUrl = root + "/archive";
        paths.searchUrl = root + "/search";
        return paths;
    }
};

// Exercise the real URL checks, then route every accepted request to the fixture.
struct PhotoNetwork : QNetworkAccessManager {
    explicit PhotoNetwork(FakeWeather &service) : port(service.server.serverPort()) {}
    int port;
    QList<QNetworkRequest> sent;
    QNetworkReply *createRequest(Operation op, const QNetworkRequest &request, QIODevice *body) override {
        sent << request;
        auto local = request;
        auto url = request.url();
        url.setScheme("http");
        url.setHost("127.0.0.1");
        url.setPort(port);
        local.setUrl(url);
        return QNetworkAccessManager::createRequest(op, local, body);
    }
};
