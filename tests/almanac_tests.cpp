#include <QRawFont>
#include <QGlyphRun>
#include <QTextLayout>
#include <QDirIterator>
#include <QDir>
#include <QFile>
#include <QFontDatabase>
#include <QImage>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QBuffer>
#include <QLocalServer>
#include <QLocalSocket>
#include <QQmlApplicationEngine>
#include <QQmlComponent>
#include <QQmlContext>
#include <QQuickItem>
#include <QQuickItemGrabResult>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QRegularExpression>
#include <QSignalSpy>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTemporaryDir>
#include <QTimeZone>
#include <QtTest>
#include <QJSEngine>

#include <memory>

#ifdef Q_OS_WIN
#include <QLockFile>
#include <qt_windows.h>
#include <wincred.h>
#endif

#include "app/backend.h"
#include "tarot/decks.h"
#include "ui/fonts.h"
#include "astrology/charts.h"
#include "journal/journal.h"
#include "settings/look.h"
#include "outdoors/outdoors.h"
#include "dictionary/photos.h"
#include "app/reminders.h"
#include "settings/theme.h"
#include "outdoors/tides.h"
#include "today/treescene.h"
#include "app/translator.h"
#include "weather/weather.h"
#include "rainmap/worldmap.h"
#include "animals/wildlife.h"

namespace {

bool write(const QString &path, const QByteArray &contents) {
    QFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(contents) == contents.size();
}

#ifndef Q_OS_WIN
int lines(const QString &path) {
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll().count('\n') : 0;
}
#endif

// The window's item with this objectName. What a Repeater, ListView or Loader
// makes isn't a QObject child of the window, so findChild never finds it; walk
// the items instead. Popups aren't items: find those with findChild.
QQuickItem *item(QQuickItem *from, const QString &name) {
    for (auto *child : from->childItems()) {
        if (child->objectName() == name)
            return child;
        if (auto *found = item(child, name))
            return found;
    }
    return nullptr;
}

#ifndef Q_OS_WIN
// A hyprctl that answers with response.json beside it and counts its calls.
QString fakeHyprctl(const QString &directory) {
    const QString command = directory + "/hyprctl";
    write(command, "#!/bin/bash\necho >> '" + directory.toUtf8() + "/calls'\ncat '" + directory.toUtf8()
                       + "/response.json'\n");
    QFile::setPermissions(command, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
    return command;
}
#endif

// A deck folder with 78 one-pixel cards.
bool makeDeck(const QString &folder, const QByteArray &json) {
    QImage pixel(1, 1, QImage::Format_RGB32);
    pixel.fill(Qt::gray);
    bool ok = QDir().mkpath(folder + "/cards");
    for (const QString &id : Decks::cardIds())
        ok = pixel.save(folder + "/cards/" + id + ".jpg") && ok;
    return write(folder + "/deck.json", json) && ok;
}

// A home with the three plugins on the bar, and an omarchy that notes each call
// and writes the setting to shell.json the way the shell does.
struct Desktop {
    QTemporaryDir dir;
    Desktop() {
        const auto plugin = [&](const char *id, const char *widget) {
            const QString folder = dir.path() + "/plugins/baldur." + id;
            QDir().mkpath(folder);
            write(folder + "/manifest.json", QByteArray("{\"id\":\"baldur.") + id + "\",\"version\":\"1.0.0\",\"barWidget\":" + widget + "}");
        };
        plugin("tarot", R"({"defaults":{"reversals":true,"deck":"rider-waite-smith"},"schema":[{"key":"reversals"},{"key":"deck"}]})");
        plugin("horoscope", R"({"defaults":{"opensOn":"today","wheelColors":"plain","lines":true,"reasons":true},"schema":[{"key":"opensOn"},{"key":"wheelColors"},{"key":"lines"},{"key":"reasons"}]})");
        plugin("moon", R"({"defaults":{"hemisphere":"north"},"schema":[{"key":"hemisphere"}]})");
        makeDeck(dir.path() + "/plugins/baldur.tarot/decks/rider-waite-smith", R"({"schemaVersion":1,"name":"Rider-Waite-Smith"})");
        QDir().mkpath(dir.path() + "/plugins/baldur.tarot/i18n");
        write(dir.path() + "/plugins/baldur.tarot/i18n/en.json", R"({"tab":"No card","major-00.name":"The Fool","major-00.up.key":"A leap","major-00.up.text":"Pack light.","major-00.up.ask":"Why not?","major-00.down.key":"Cold feet","major-00.down.text":"Wait.","major-77.nothing":3,"cups-14.name":"King of Cups"})");
        write(dir.path() + "/shell.json", R"({"bar":{"layout":{"center":[{"id":"baldur.moon"},{"id":"baldur.tarot"}],"right":[{"id":"baldur.horoscope"}]}}})");
#ifndef Q_OS_WIN
        write(paths().omarchy, "#!/bin/bash\ncd '" + dir.path().toUtf8() + "'\necho \"$*\" >> calls\n"
            "jq --arg id \"$3\" --arg key \"$4\" --argjson value \"$5\" '(.bar.layout[][] | select(.id == $id))[$key] = $value' shell.json > new && mv new shell.json\n");
        QFile::setPermissions(paths().omarchy, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
#endif

    }
    Backend::Paths paths() const {
        return {dir.path() + "/shell.json", dir.path() + "/plugins", dir.path() + "/own", dir.path() + "/omarchy", "true"};
    }
    QStringList calls() const {
        QFile file(dir.path() + "/calls");
        return file.open(QIODevice::ReadOnly) ? QString::fromUtf8(file.readAll()).split('\n', Qt::SkipEmptyParts) : QStringList();
    }
};

// Open-Meteo, as far as Weather can tell: answers by path, and notes each request.
// The horoscope's words: something for every house, and one key that isn't wanted.
QByteArray allHouses() {
    QJsonObject words{{"natal.Sun.aries", "You start things."}, {"tab.today", "no"}, {"houseLine", "Moon in your %1 house"}};
    for (int house = 1; house <= 12; ++house)
        for (int variant = 0; variant < 2; ++variant)
            words[QString("house.%1.%2.head").arg(house).arg(variant)] = "A test day.";
    return QJsonDocument(words).toJson();
}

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

QJsonObject readCatalog(const QString &path) {
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? QJsonDocument::fromJson(file.readAll()).object() : QJsonObject();
}

// The placeholders in a text, sorted: %1 to %99, and the count (%n, %Ln).
QStringList placeholders(const QString &text) {
    static const QRegularExpression placeholder("%L?(?:[1-9][0-9]?|n)");
    QStringList found;
    for (auto it = placeholder.globalMatch(text); it.hasNext();)
        found << it.next().captured();
    found.sort();
    return found;
}

// Every text the sources hand to qsTr() or tr(), and whether a call passes it
// a count. It walks the code a token at a time, so a string never hides a
// comment or the other way round, C++'s adjacent literals join, and QML's
// single quotes count. A text that isn't a literal can't be in a catalog.
QMap<QString, bool> translatables(const QString &folder, QStringList *problems) {
    QMap<QString, bool> found;
    for (QDirIterator each(folder, {"*.qml", "*.js", "*.cpp", "*.h"}, QDir::Files, QDirIterator::Subdirectories); each.hasNext();) {
        const QFileInfo info(each.next());
        QFile file(info.filePath());
        if (!file.open(QIODevice::ReadOnly))
            continue;
        const QString code = QString::fromUtf8(file.readAll());
        qsizetype i = 0;
        auto literal = [&](QString *text) {
            const QChar quote = code[i++];
            for (; i < code.size() && code[i] != quote; ++i) {
                if (code[i] == '\\' && i + 1 < code.size()) {
                    const QChar escaped = code[++i];
                    const int digits = escaped == 'u' ? 4 : escaped == 'x' ? 2 : 0;
                    bool hex = false;
                    const ushort unit = code.mid(i + 1, digits).toUShort(&hex, 16);
                    if (digits && hex) {
                        *text += QChar(unit);
                        i += digits;
                    } else {
                        *text += escaped == 'n' ? QChar('\n') : escaped == 't' ? QChar('\t') : escaped;
                    }
                } else {
                    *text += code[i];
                }
            }
            ++i;
        };
        auto skipSpace = [&] {
            while (i < code.size() && code[i].isSpace())
                ++i;
        };
        while (i < code.size()) {
            const QChar c = code[i];
            if (code.mid(i, 2) == "//") {
                i = code.indexOf('\n', i);
                if (i < 0)
                    break;
            } else if (code.mid(i, 2) == "/*") {
                i = code.indexOf("*/", i + 2);
                if (i < 0)
                    break;
                i += 2;
            } else if (c == '"' || c == '\'') {
                QString skipped;
                literal(&skipped);
            } else if (c.isLetter() || c == '_') {
                const qsizetype start = i;
                while (i < code.size() && (code[i].isLetterOrNumber() || code[i] == '_'))
                    ++i;
                const QString word = code.mid(start, i - start);
                skipSpace();
                if ((word != "qsTr" && word != "tr") || i >= code.size() || code[i] != '(')
                    continue;
                ++i;
                skipSpace();
                if (i >= code.size() || (code[i] != '"' && code[i] != '\'')) {
                    *problems << info.fileName() + ": not a literal: " + code.mid(start, 40);
                    continue;
                }
                QString text;
                do {
                    literal(&text);
                    skipSpace();
                } while (i < code.size() && code[i] == '"');
                // The arguments after the text, to the call's closing parenthesis.
                int depth = 0, commas = 0;
                while (i < code.size()) {
                    const QChar d = code[i];
                    if (d == '"' || d == '\'') {
                        QString skipped;
                        literal(&skipped);
                        continue;
                    }
                    if (d == '(' || d == '[' || d == '{')
                        ++depth;
                    else if ((d == ')' || d == ']' || d == '}') && depth-- == 0)
                        break;
                    else if (d == ',' && depth == 0)
                        ++commas;
                    ++i;
                }
                found[text] = found.value(text) || commas >= 2;
            } else {
                ++i;
            }
        }
    }
    return found;
}

} // namespace

class AlmanacTests : public QObject {
    Q_OBJECT

private slots:
    void initTestCase() {
        QQuickStyle::setStyle("Material");
        QVERIFY(loadFonts());
        QVERIFY(QFontDatabase::families().contains("Manaspace"));
        QVERIFY(QFontDatabase::families().contains("Departure Mono"));
    }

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

    void yearTurnsWhenTheSkySays() {
        // Times from astronomy-engine, to the minute, in UTC.
        QQmlEngine engine;
        QQmlComponent component(&engine);
        component.setData("import QtQml\nimport 'qrc:/Year.js' as Year\nQtObject {\n"
                          "function solar(y, l) { return Year.solar(y, l) }\n"
                          "function wheel(now, south) { return Year.wheel(now, south).map(p => p.key).join(' ') }\n"
                          "function holidays(y, country) { return Year.holidays(y, country).map(h => h.key + (new Date(h.ms).getMonth() + 1) + '/' + new Date(h.ms).getDate()).join(' ') }\n"
                          "function shown(now, show) { return Year.upcoming(now, false, 500, show, 'US').map(e => e.kind).join(' ') }\n"
                          "function round(now, show) { let e = { key: 'none', ms: now }; const keys = [];\n"
                          "  for (let i = 0; i < 60; ++i) { const n = Year.beside(e, 1, false, show, 'US'); if (Year.beside(n, -1, false, show, 'US').key !== e.key && i) return 'stuck at ' + n.key; e = n; keys.push(n.key) } return keys.join(' ') }\n"
                          "function month(from, to) { const d = Year.byDay(from, to, false, 'both', 'US'); return Object.keys(d).map(k => k + ':' + d[k].map(e => e.key).join('+')).join(' ') }\n"
                          "function coming(now, south) { return Year.upcoming(now, south, 40).map(e => e.key + new Date(e.ms).getDate()).join(' ') }\n}", {});
        std::unique_ptr<QObject> year(component.create());
        QVERIFY2(year, qPrintable(component.errorString()));
        const auto call = [&](const char *name, const QVariant &a, const QVariant &b) {
            QVariant result;
            QMetaObject::invokeMethod(year.get(), name, Q_RETURN_ARG(QVariant, result), Q_ARG(QVariant, a), Q_ARG(QVariant, b));
            return result;
        };
        const struct { int year, sun; const char *time; } known[] = {
            {1960, 0, "1960-03-20T14:42:00Z"},
            {1960, 90, "1960-06-21T09:42:00Z"},
            {1960, 180, "1960-09-23T00:58:00Z"},
            {1960, 270, "1960-12-21T20:26:00Z"},
            {2026, 0, "2026-03-20T14:45:00Z"},
            {2026, 90, "2026-06-21T08:25:00Z"},
            {2026, 180, "2026-09-23T00:05:00Z"},
            {2026, 270, "2026-12-21T20:50:00Z"},
            {2027, 0, "2027-03-20T20:24:00Z"},
            {2027, 90, "2027-06-21T14:10:00Z"},
            {2027, 180, "2027-09-23T06:01:00Z"},
            {2027, 270, "2027-12-22T02:42:00Z"},
            {2050, 0, "2050-03-20T10:19:00Z"},
            {2050, 90, "2050-06-21T03:32:00Z"},
            {2050, 180, "2050-09-22T19:28:00Z"},
            {2050, 270, "2050-12-21T16:38:00Z"}};
        for (const auto &k : known) {
            const auto expected = QDateTime::fromString(k.time, Qt::ISODate).toMSecsSinceEpoch();
            QVERIFY2(qAbs(call("solar", k.year, k.sun).toDouble() - expected) < 120000, k.time);
        }
        const double now = QDateTime(QDate(2027, 8, 20), QTime(12, 0)).toMSecsSinceEpoch();
        QCOMPARE(call("wheel", now, false).toString(), QString("yule imbolc ostara beltane litha lughnasadh mabon samhain"));
        QCOMPARE(call("wheel", now, true).toString(), QString("litha lughnasadh mabon samhain yule imbolc ostara beltane"));
        const QString north = call("coming", now, false).toString(), south = call("coming", now, true).toString();
        QVERIFY2(north.contains("harvest15") && north.contains("samhain31 allHallows1 allSouls2 martinmas11"), qPrintable(north));
        QVERIFY2(!south.contains("harvest") && south.contains("beltane31 allHallows1"), qPrintable(south));

        // Holidays that move, in years whose dates are known.
        const struct { int year; const char *country, *days; } moving[] = {
            {2027, "US", "kingDay1/18 presidentsDay2/15 easter3/28 goodFriday3/26 mothersDay5/9 memorialDay5/31 fathersDay6/20 laborDay9/6 columbusDay10/11 thanksgiving11/25"},
            {2026, "US", "easter4/5 memorialDay5/25 thanksgiving11/26"},
            {2038, "US", "easter4/25"},
            {2008, "GB", "easter3/23 motheringSunday3/2 fathersDay6/15 boxingDay12/26"},
            {2027, "CA", "victoriaDay5/24 thanksgiving10/11 canadaDay7/1"},
            {2026, "CA", "victoriaDay5/18"},
            {2027, "AU", "mothersDay5/9 fathersDay9/5 anzacDay4/25"},
            {2027, "DK", "workersDay5/1 christmas12/25"}};
        for (const auto &m : moving) {
            const QStringList there = call("holidays", m.year, m.country).toString().split(' ');
            for (const QString &day : QString(m.days).split(' '))
                QVERIFY2(there.contains(day), qPrintable(QString::number(m.year) + m.country + day + ": " + there.join(' ')));
            QCOMPARE(there.filter("independenceDay").isEmpty(), QString(m.country) != "US");
        }
        // The calendar has no festivals of the wheel, and the wheel no holidays.
        const QString plain = call("shown", now, "calendar").toString(), old = call("shown", now, "wheel").toString(), both = call("shown", now, "both").toString();
        QVERIFY(plain.contains("holiday") && plain.contains("season") && plain.contains("full") && !plain.contains("sabbat") && !plain.contains("feast"));
        QVERIFY(old.contains("sabbat") && old.contains("feast") && !old.contains("holiday") && !old.contains("season"));
        QVERIFY(both.contains("sabbat") && both.contains("feast") && both.contains("holiday") && !both.contains("season"));
        // Stepping gets past days with two, over New Year, and back the same way.
        const QString steps = call("round", now, "both").toString();
        QVERIFY2(steps.contains("halloween samhain") && steps.contains("newYearsEve newYear kingDay"), qPrintable(steps));
        QVERIFY(!call("round", now, "calendar").toString().contains("samhain"));
        const auto start = [](int month) { return double(QDateTime(QDate(2027, month, 1), QTime(0, 0)).toMSecsSinceEpoch()); };
        const QString october = call("month", start(10), start(11)).toString();
        QVERIFY2(october.startsWith("11:columbusDay") && october.endsWith("31:halloween+samhain"), qPrintable(october));
    }

    void decksDropWhatIsWrong() {
        QTemporaryDir dir;
        QVERIFY(makeDeck(dir.path() + "/good", R"({"schemaVersion":1,"name":"Good\nDeck","aspect":0.6,"back":"../x.jpg","colors":{"card":"red","line":"#abcdef"}})"));
        QVERIFY(makeDeck(dir.path() + "/Bad Name", R"({"schemaVersion":1})"));
        QVERIFY(makeDeck(dir.path() + "/newer", R"({"schemaVersion":2})"));
        QVERIFY(makeDeck(dir.path() + "/broken", "{"));
        const QVariantList decks = Decks::list({dir.path(), dir.path() + "/nowhere"});
        QCOMPARE(decks.size(), 1);
        const QVariantMap deck = decks.first().toMap();
        QCOMPARE(deck.value("name").toString(), QString("Good Deck"));
        QCOMPARE(deck.value("aspect").toDouble(), 0.6);
        QCOMPARE(deck.value("back").toString(), QString());
        QCOMPARE(deck.value("card").toString(), QString("#07090e"));
        QCOMPARE(deck.value("line").toString(), QString("#abcdef"));
        QCOMPARE(deck.value("cards").toStringList().size(), 78);
        QCOMPARE(deck.value("missing").toInt(), 0);
        QVERIFY(QFile::remove(dir.path() + "/good/cards/cups-03.jpg"));
        QCOMPARE(Decks::read(dir.path() + "/good").value("missing").toInt(), 1);
    }

    void ownDeckReplacesTheBundledOne() {
        QTemporaryDir dir;
        QVERIFY(makeDeck(dir.path() + "/a/same", R"({"schemaVersion":1,"name":"Bundled"})"));
        QVERIFY(makeDeck(dir.path() + "/b/same", R"({"schemaVersion":1,"name":"Mine"})"));
        const QVariantList decks = Decks::list({dir.path() + "/a", dir.path() + "/b"});
        QCOMPARE(decks.size(), 1);
        QCOMPARE(decks.first().toMap().value("name").toString(), QString("Mine"));
    }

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

    void zonesFollowTheScale() {
        const auto zone = [](double f) { return Weather::zoneOf((f - 32) * 5 / 9 + 1e-9); };
        QCOMPARE(zone(-70), QString("1a"));
        QCOMPARE(zone(-60), QString("1a"));
        QCOMPARE(zone(-55), QString("1b"));
        QCOMPARE(zone(12), QString("8a"));
        QCOMPARE(zone(15), QString("8b"));
        QCOMPARE(zone(20), QString("9a"));
        QCOMPARE(zone(99), QString("13b"));
    }

    void frostDatesNorthSouthAndNone() {
        const auto climate = [](bool south, double cold) {
            QList<double> lows;
            for (QDate d(2016, 1, 1); d.year() < 2026; d = d.addDays(1)) {
                // The last frost moves a day later each year.
                const int shift = d.year() - 2016, day = d.dayOfYear();
                const bool frost = south ? day >= 130 && day <= 240 + shift : day <= 90 + shift || day >= 300;
                lows << (frost ? cold : 10);
            }
            return Weather::climateFrom(QDate(2016, 1, 1), lows, south);
        };
        const QVariantMap north = climate(false, -10), south = climate(true, -2), none = climate(false, 3);
        QCOMPARE(north.value("years").toInt(), 10);
        QCOMPARE(north.value("lastFrost").toInt(), 95);
        QCOMPARE(north.value("lastFrostLate").toInt(), 97);
        QCOMPARE(north.value("firstFrost").toInt(), 300);
        QCOMPARE(north.value("zone").toString(), QString("8a"));
        QCOMPARE(south.value("lastFrost").toInt(), 245);
        QCOMPARE(south.value("firstFrost").toInt(), 130);
        QCOMPARE(none.value("frostYears").toInt(), 0);
        QVERIFY(!none.contains("lastFrost"));
        QVERIFY(Weather::climateFrom(QDate(), {}, false).isEmpty());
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

    void savedForecastAndTownTime() {
        QTemporaryDir dir;
        FakeWeather service;
        auto paths = service.paths(dir.path());
        const QJsonObject place{{"name", "Testby"}, {"latitude", 1}, {"longitude", 2}};
        QDir().mkpath(QFileInfo(paths.settings).path());
        QDir().mkpath(QFileInfo(paths.cache).path());
        QVERIFY(write(paths.settings, QJsonDocument(place).toJson()));
        auto forecast = QJsonDocument::fromJson(FakeWeather::answer("/forecast")).object();
        forecast["timezone"] = "CET";
        forecast["current"] = QJsonObject{{"time", "2026-03-29T03:00"}, {"temperature_2m", 5}};
        forecast["daily"] = QJsonObject{{"time", QJsonArray{"2026-03-29"}}, {"temperature_2m_min", QJsonArray{1}},
                                        {"temperature_2m_max", QJsonArray{9}}, {"sunrise", QJsonArray{"2026-03-29T06:30"}}};
        forecast["hourly"] = QJsonObject{{"time", QJsonArray{"2026-03-29T01:00", "2026-03-29T02:00", "2026-03-29T03:00"}},
                                         {"temperature_2m", QJsonArray{4, 4, 5}}};
        forecast["utc_offset_seconds"] = 3600;
        for (bool old : {false, true}) {
            if (old)
                forecast.remove("hourly");
            auto cache = place;
            cache["forecast"] = QString::fromUtf8(QJsonDocument(forecast).toJson());
            cache["updated"] = double(QDateTime::currentMSecsSinceEpoch() + (old ? 0 : 86400000));
            cache["climate"] = QJsonObject{{"years", 20}, {"zone", "8a"}, {"warmth", QJsonArray()}};
            QVERIFY(write(paths.cache, QJsonDocument(cache).toJson()));
            Weather weather(paths);
            weather.setForeground(false);
            weather.refresh(true);
            QVERIFY(!weather.busy());
            QCOMPARE(weather.hours().size(), old ? 0 : 2);
            const auto day = weather.days().first().toMap();
            QCOMPARE(weather.dayName(day.value("date").toDouble(), "yyyy-MM-dd"), QString("2026-03-29"));
            QCOMPARE(weather.clock(day.value("sunrise").toDouble()), QLocale().toString(QTime(6, 30), QLocale::ShortFormat).replace(QChar(0x202f), QChar(0xa0)));
            QCOMPARE(weather.updated() == 0, old);
            const auto stamp = [](const QString &iso) { return QDateTime::fromString(iso, Qt::ISODate).toMSecsSinceEpoch(); };
            QCOMPARE(weather.townHour(stamp("2026-03-29T00:30Z")), stamp("2026-03-29T01:00Z"));
            QCOMPARE(weather.townHour(stamp("2026-03-29T01:30Z")), stamp("2026-03-29T03:00Z"));
            QCOMPARE(weather.townHour(stamp("2026-10-25T01:30Z")), stamp("2026-10-25T02:00Z"));
            weather.setForeground(true);
            QTRY_VERIFY(!weather.busy());
            weather.setForeground(true);
            QVERIFY(!weather.busy());
            QCOMPARE(weather.hours().size(), 168);
        }
        QCOMPARE(service.asked.size(), 2);
        QCOMPARE(service.asked.filter("/forecast").size(), 2);
    }

    void secondTownIsAskedForAtOnce() {
        QTemporaryDir dir;
        FakeWeather service;
        Weather weather(service.paths(dir.path()));
        for (int i = 1; i < 3; ++i) {
            weather.choose({{"name", "Testby"}, {"latitude", i}, {"longitude", 2}});
            QTRY_VERIFY(!weather.busy());
            QCOMPARE(weather.days().size(), 7);
            QCOMPARE(service.asked.filter("/forecast").size(), i);
        }
    }

    void weatherSourcesAndKeys() {
        QTemporaryDir dir;
        FakeWeather service;
        const auto paths = service.paths(dir.path());
#ifndef Q_OS_WIN
        // Stands in for the keyring: notes its arguments, and keeps what it is told.
        QVERIFY(write(paths.secretTool, "#!/bin/sh\ncd \"$(dirname \"$0\")\"\necho \"$@\" >> arguments\nif [ \"$1\" = store ]; then cat > kept; else cat kept; fi\n"));
        QFile::setPermissions(paths.secretTool, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
#endif
        {
            Weather weather(paths);
            weather.choose({{"name", "Testby"}, {"country", "US"}, {"latitude", 40}, {"longitude", -75}});
            QTRY_VERIFY(!weather.busy());
            weather.useSource("OpenWeather", "bad-key");
            QTRY_VERIFY(!weather.busy());
            // A failed test changes nothing and doesn't stop the source in use.
            QCOMPARE(weather.source(), QString("Open-Meteo"));
            QVERIFY(weather.problem().isEmpty() && !weather.property("notice").toString().isEmpty());
            QCOMPARE(weather.days().size(), 7);
            // The same key again waits; another may be tried at once.
            const auto sent = service.asked.size();
            weather.useSource("OpenWeather", "bad-key");
            QVERIFY(!weather.busy());
            QCOMPARE(service.asked.size(), sent);

            weather.useSource("OpenWeather", "tell-nobody");
            QTRY_VERIFY(!weather.busy());
            QCOMPARE(weather.source(), QString("OpenWeather"));
            auto day = weather.days().first().toMap(), hour = weather.hours().first().toMap();
            QCOMPARE(day["high"].toDouble(), 5.0);
            QCOMPARE(day["rain"].toDouble(), 1.5);
            QCOMPARE(day["code"].toInt(), 3);
            QCOMPARE(weather.now()["code"].toInt(), 73);
            QCOMPARE(hour["wind"].toDouble(), 36.0);
            QCOMPARE(hour["chance"].toDouble(), 40.0);
            const auto graphed = [&](double rain) {
                const auto first = weather.hours().first().toMap();
                return first["feels"].toDouble() == -1 && first["dew"].toDouble() == 1.5 && qFuzzyCompare(first["cloud"].toDouble(), 80.0)
                    && first["rain"].toDouble() == rain;
            };
            QVERIFY(graphed(0.7));
            QCOMPARE(QDateTime::fromMSecsSinceEpoch(hour["time"].toLongLong(), QTimeZone::UTC).time(), QTime(11, 0));
            QVERIFY(!day.contains("uv"));

            weather.useSource("Pirate Weather", "tell-nobody");
            QTRY_VERIFY(!weather.busy());
            QCOMPARE(weather.source(), QString("Pirate Weather"));
            day = weather.days().first().toMap();
            QCOMPARE(day["rain"].toDouble(), 12.0);
            QCOMPARE(day["code"].toInt(), 73);
            QCOMPARE(weather.hours().first().toMap()["humidity"].toDouble(), 50.0);
            QVERIFY(graphed(0.2));

            weather.setSharing(true);
            const QString shared = paths.state + "/weather.json";
#ifndef Q_OS_WIN
            QCOMPARE(QFile::permissions(shared) & (QFile::ReadGroup | QFile::ReadOther), QFile::Permissions());
#endif
            QCOMPARE(readCatalog(shared)["source"].toString(), QString("Pirate Weather"));
        }
        // The next start gets the key from the keyring; it is in no other file.
        {
            Weather again(paths);
            QTRY_VERIFY(!again.busy());
            const auto before = service.asked.size();
            again.refresh(true);
            QTRY_VERIFY(!again.busy());
            QCOMPARE(service.asked.size(), before + 1);
            QVERIFY(service.asked.last().contains("/pirate/tell-nobody/40.00,-75.00"));
        }
        QDirIterator files(dir.path(), QDir::Files | QDir::Hidden, QDirIterator::Subdirectories);
        int holding = 0;
        while (files.hasNext()) {
            QFile file(files.next());
            QVERIFY(file.open(QIODevice::ReadOnly));
            holding += file.readAll().contains("tell-nobody");
        }
#ifdef Q_OS_WIN
        QCOMPARE(holding, 0);
#else
        QCOMPARE(holding, 1);
#endif

        // A keyed source stops at a hundred a day, also after a restart.
        auto counts = readCatalog(paths.state + "/requests.json");
        auto entry = counts["Pirate Weather"].toObject();
        QCOMPARE(entry["calls"].toInt(), 2);
        entry["calls"] = 100;
        counts["Pirate Weather"] = entry;
        QVERIFY(write(paths.state + "/requests.json", QJsonDocument(counts).toJson()));
        Weather capped(paths);
        QTRY_VERIFY(!capped.busy());
        const auto before = service.asked.size();
        capped.refresh(true);
        QVERIFY(!capped.busy());
        QCOMPARE(service.asked.size(), before);

        capped.useSource("NWS");
        QTRY_VERIFY(!capped.busy());
        QCOMPARE(capped.source(), QString("NWS"));
#ifdef Q_OS_WIN
        PCREDENTIALW credential = nullptr;
        QVERIFY(!CredReadW((service.prefix + "Pirate Weather").toStdWString().c_str(), CRED_TYPE_GENERIC, 0, &credential));
        QCOMPARE(GetLastError(), DWORD(ERROR_NOT_FOUND));
#endif
        QCOMPARE(capped.days().first().toMap()["high"].toDouble(), 10.0);
        QCOMPARE(capped.days().first().toMap()["low"].toDouble(), 0.0);
        QCOMPARE(capped.now()["windFrom"].toDouble(), 180.0);
        QCOMPARE(capped.hours().first().toMap()["dew"].toDouble(), 2.5);
        // Outside the US it hands over to Open-Meteo rather than leaving no weather.
        capped.choose({{"name", "Testby"}, {"country", "DK"}, {"latitude", 55}, {"longitude", 11}});
        QTRY_VERIFY(!capped.busy());
        QCOMPARE(capped.source(), QString("Open-Meteo"));
        QCOMPARE(capped.days().size(), 7);
    }

    void limitsHoldForTestsToo() {
        QTemporaryDir dir;
        FakeWeather service;
        Weather weather(service.paths(dir.path()));
        weather.choose({{"name", "Testby"}, {"latitude", 55}, {"longitude", 11}});
        QTRY_VERIFY(!weather.busy());
        // The forecast in use is told to wait: testing the same source waits as well.
        service.status = "429 Too Many Requests\r\nRetry-After: 900";
        weather.refresh(true);
        QTRY_VERIFY(!weather.busy());
        const auto sent = service.asked.size();
        weather.useSource("Open-Meteo");
        QVERIFY(!weather.busy());
        QCOMPARE(service.asked.size(), sent);
        // Another source isn't held up by it, and going on with it isn't either.
        service.status = "200 OK";
        weather.useSource("Pirate Weather", "three");
        QTRY_COMPARE(weather.source(), QString("Pirate Weather"));
        QTRY_VERIFY(!weather.busy());
        const auto then = service.asked.size();
        weather.refresh(true);
        QTRY_VERIFY(service.asked.size() > then);
        QTRY_VERIFY(!weather.busy());
        // Back to the first, which still has to wait.
        const auto last = service.asked.size();
        weather.useSource("Open-Meteo");
        QVERIFY(!weather.busy());
        QCOMPARE(service.asked.size(), last);
    }

    void waitOfATestOutlastsASwitch() {
        QTemporaryDir dir;
        FakeWeather service;
        Weather weather(service.paths(dir.path()));
        weather.choose({{"name", "Testby"}, {"latitude", 55}, {"longitude", 11}});
        QTRY_VERIFY(!weather.busy());
        service.status = "429 Too Many Requests\r\nRetry-After: 900";
        weather.useSource("Open-Meteo");
        QTRY_VERIFY(!weather.busy());
        service.status = "200 OK";
        weather.useSource("Pirate Weather", "three");
        QTRY_COMPARE(weather.source(), QString("Pirate Weather"));
        QTRY_VERIFY(!weather.busy());
        const auto sent = service.asked.size();
        weather.useSource("Open-Meteo");
        QVERIFY(!weather.busy());
        QCOMPARE(service.asked.size(), sent);
    }

    void midnightMovesTheDaysOn() {
        QTemporaryDir dir;
        FakeWeather service;
        const auto paths = service.paths(dir.path());
        QDir().mkpath(QFileInfo(paths.settings).path());
        QDir().mkpath(QFileInfo(paths.cache).path());
        QVERIFY(write(paths.settings, R"({"name":"Testby","latitude":1,"longitude":2,"zone":"Asia/Tokyo"})"));
        const auto now = QDateTime::currentDateTimeUtc();
        const QDate today = now.toTimeZone(QTimeZone("Asia/Tokyo")).date();
        const auto days = [&](int from, int to, double rain) {
            QJsonArray list;
            for (int i = from; i <= to; ++i)
                list << QJsonObject{{"date", double(today.addDays(i).startOfDay(QTimeZone::UTC).toMSecsSinceEpoch())}, {"high", 20}, {"rain", rain}};
            return list;
        };
        const auto cache = [&](int from, int to) {
            return QJsonDocument(QJsonObject{{"latitude", 1}, {"longitude", 2}, {"zone", "Asia/Tokyo"}, {"source", "Open-Meteo"}, {"updated", double(now.toMSecsSinceEpoch())}, {"before", 7},
                {"days", days(from, to, 5)}, {"past", days(from - 7, from - 1, 1)}, {"hours", QJsonArray{QJsonObject{{"time", 1}}}}, {"climate", QJsonObject{{"years", 20}, {"zone", "8a"}, {"warmth", QJsonArray()}}}}).toJson();
        };
        QVERIFY(write(paths.cache, cache(-1, 5)));
        Weather weather(paths);
        QCOMPARE(weather.days().size(), 7);
        weather.setForeground(true);
        QCOMPARE(weather.days().size(), 6);
        QCOMPARE(weather.days().first().toMap()["date"].toDouble(), double(today.startOfDay(QTimeZone::UTC).toMSecsSinceEpoch()));
        QCOMPARE(weather.past().size(), 7);
        QCOMPARE(weather.rainBefore(), 11.0);
        // A source that tells of no past: yesterday is remembered, over a refresh too.
        auto bare = QJsonDocument::fromJson(cache(-1, 5)).object();
        bare["past"] = QJsonArray();
        QVERIFY(write(paths.cache, QJsonDocument(bare).toJson()));
        Weather short_(paths);
        short_.setForeground(true);
        QCOMPARE(short_.past().size(), 1);
        QCOMPARE(short_.past()[0].toMap()["rain"].toDouble(), 5.0);
        QVERIFY(std::isnan(short_.rainBefore()));
        short_.useSource("Pirate Weather", "key");
        QTRY_COMPARE(short_.source(), QString("Pirate Weather"));
        QCOMPARE(short_.past().size(), 1);
        QCOMPARE(short_.past()[0].toMap()["rain"].toDouble(), 5.0);
        QFile::remove(paths.settings + ".options");
        // One that has run out stays, with its age.
        QVERIFY(write(paths.cache, cache(-9, -3)));
        Weather old(paths);
        old.setForeground(true);
        QCOMPARE(old.days().size(), 7);
        // The town's clock is known before any forecast is.
        QFile::remove(paths.cache);
        Weather fresh(paths);
        QVERIFY(fresh.zoned());
        QCOMPARE(fresh.wall(0), 9 * 3600000.0);
        QCOMPARE(fresh.townHour(0), 9 * 3600000.0);
        QVERIFY(write(paths.settings, R"({"name":"Testby","latitude":1,"longitude":2,"zone":"Moon/Base"})"));
        QVERIFY(!Weather(paths).zoned());
    }

    void windowsKeepEachOthersChanges() {
        QTemporaryDir dir;
        const Outdoors::Paths paths{dir.path() + "/seasons.json", "true", dir.path() + "/reminders"};
        Outdoors one(paths), two(paths);
        QCOMPARE(one.add("Deer", "2026-10-01", "2026-11-01", false), QString());
        QCOMPARE(two.add("Trout", "2026-04-01", "2026-09-30", true), QString());
        one.setLate(false);
        QCOMPARE(one.seasons().size(), 2);
        one.remove(0);
        Outdoors again(paths);
        QCOMPARE(again.seasons().size(), 1);
        QCOMPARE(again.seasons()[0].toMap()["name"].toString(), QString("Deer"));
        QVERIFY(!again.late());
        // A damaged file, or nowhere to write: it says so and shows nothing that isn't kept.
        QVERIFY(write(paths.file, "{\"seasons\": ["));
        QCOMPARE(one.add("Elk", "2026-10-01", "2026-11-01", false), QString("save"));
        QCOMPARE(one.seasons().size(), 1);
        QFile file(paths.file);
        QVERIFY(file.open(QIODevice::ReadOnly));
        QCOMPARE(file.readAll(), QByteArray("{\"seasons\": ["));
        QVERIFY(write(dir.path() + "/flat", "x"));
        Outdoors nowhere({dir.path() + "/flat/seasons.json", "true", {}});
        QCOMPARE(nowhere.add("Elk", "2026-10-01", "2026-11-01", false), QString("save"));
        QVERIFY(nowhere.seasons().isEmpty());

        const Charts::Paths people{dir.path() + "/birth.json", dir.path() + "/people.json", dir.path()};
        const QVariantMap place{{"name", "Testby"}, {"latitude", 55.0}, {"longitude", 11.0}, {"zone", "Europe/Copenhagen"}};
        const auto person = [&](const char *name) { return QVariantMap{{"id", ""}, {"name", name}, {"date", "1990-05-01"}, {"time", ""}, {"place", place}}; };
        Charts here(people), there(people);
        QVERIFY(!here.save(person("Anna")).contains("problem"));
        QVERIFY(!there.save(person("Bo")).contains("problem"));
        QCOMPARE(there.people().size(), 2);
        const QByteArray damaged = "{\"people\": [{";
        QVERIFY(write(people.people, damaged));
        QCOMPARE(here.save(person("Cleo"))["problem"].toString(), QString("broken"));
        QVERIFY(!here.remove("x"));
        QFile kept(people.people);
        QVERIFY(kept.open(QIODevice::ReadOnly));
        QCOMPARE(kept.readAll(), damaged);
    }

    void townsAreFoundByStateCode() {
        QQmlEngine engine;
        QQmlComponent component(&engine);
        component.setData("import QtQml\nimport 'qrc:/Places.js' as Places\nQtObject { function count(area) { return Places.find({ text: '\\nnewtown\\tNewtown\\t\\tOhio\\tOH\\tUS\\t39.1\\t-84.4\\t0\\n', zones: ['America/New_York'] }, 'newtown', [area], true, 5).length } }", {});
        QScopedPointer<QObject> object(component.create());
        QVERIFY2(object, qPrintable(component.errorString()));
        for (const auto &[area, count] : {std::pair("oh", 1), std::pair("ohio", 1), std::pair("us", 1), std::pair("tx", 0)}) {
            QVariant said;
            QMetaObject::invokeMethod(object.data(), "count", Q_RETURN_ARG(QVariant, said), Q_ARG(QVariant, area));
            QCOMPARE(said.toInt(), count);
        }
    }

    void limitedSourceWaits() {
        QTemporaryDir dir;
        FakeWeather service;
        Weather weather(service.paths(dir.path()));
        weather.choose({{"name", "Testby"}, {"latitude", 55}, {"longitude", 11}});
        QTRY_VERIFY(!weather.busy());
        service.status = "429 Too Many Requests\r\nRetry-After: 900";
        weather.useSource("OpenWeather", "one");
        QTRY_VERIFY(!weather.busy());
        const auto sent = service.asked.size();
        weather.useSource("OpenWeather", "two");
        QVERIFY(!weather.busy());
        QCOMPARE(service.asked.size(), sent);
        service.status = "200 OK";
        weather.useSource("Pirate Weather", "three");
        QTRY_COMPARE(weather.source(), QString("Pirate Weather"));
    }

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

    void wildlifePausesBetweenRequests() {
        QTemporaryDir dir;
        FakeWeather service;
        Weather weather(service.paths(dir.path()));
        weather.setForeground(false);
        weather.choose({{"name", "Testby"}, {"latitude", 1}, {"longitude", 2}});
        Wildlife wildlife(&weather, service.wildPaths(dir.path()));
        wildlife.setOn(true);
        wildlife.setViewing(false);
        QTRY_VERIFY(!wildlife.busy());
        QCOMPARE(service.asked.size(), 1);
        wildlife.setViewing(true);
        QTRY_COMPARE(wildlife.birds().size(), 2);
        QCOMPARE(service.asked.size(), 4);
        QSignalSpy told(&wildlife, &Wildlife::told);
        wildlife.describe(7);
        wildlife.describe(7);
        QTRY_VERIFY(!wildlife.busy());
        QCOMPARE(service.asked.size(), 5);
        QCOMPARE(told.size(), 1);
        // One picked while another is being asked about gets its own answer.
        wildlife.describe(7);
        wildlife.describe(9);
        wildlife.describe(8);
        QTRY_COMPARE(told.size(), 3);
        QCOMPARE(told.last().first().toInt(), 8);
        QVERIFY(service.asked.last().startsWith("/wild/taxa/8"));
        QCOMPARE(service.asked.size(), 7);
    }

    void forgetStopsSightings() {
        QTemporaryDir dir;
        FakeWeather service;
        Weather weather(service.paths(dir.path()));
        weather.setForeground(false);
        weather.choose({{"name", "Testby"}, {"latitude", 1}, {"longitude", 2}});
        Wildlife wildlife(&weather, service.wildPaths(dir.path()));
        wildlife.setOn(true);
        weather.forget();
        QTRY_VERIFY(!wildlife.busy());
        QCOMPARE(service.asked.size(), 1);
        QVERIFY(wildlife.birds().isEmpty());
        QVERIFY(!QFile::exists(service.wildPaths(dir.path()).cache));
    }

    void badArchiveKeepsForecast() {
        QTemporaryDir dir;
        FakeWeather service;
        auto paths = service.paths(dir.path());
        paths.archiveUrl = paths.searchUrl; // Valid JSON without any lows.
        Weather weather(paths);
        weather.choose({{"name", "Testby"}, {"latitude", 1}, {"longitude", 2}});
        QTRY_VERIFY(!weather.busy());
        QVERIFY(!weather.problem().isEmpty());
        QCOMPARE(weather.days().size(), 7);
        QVERIFY(weather.climate().isEmpty());
        for (int i = 0; i < 20; ++i) {
            weather.setForeground(false);
            weather.setForeground(true);
            weather.refresh(true);
            QVERIFY(!weather.busy());
        }
        QCOMPARE(service.asked.size(), 2);
    }

    void failedRequestsWait() {
        QTemporaryDir dir;
        FakeWeather service;
        service.broken = true;
        Weather weather(service.paths(dir.path()));
        weather.choose({{"name", "Testby"}, {"latitude", 1}, {"longitude", 2}});
        Wildlife wildlife(&weather, service.wildPaths(dir.path()));
        wildlife.setOn(true);
        for (int i = 0; i < 20; ++i) {
            QTRY_VERIFY(!weather.busy() && !wildlife.busy());
            weather.refresh();
            wildlife.refresh();
        }
        QTRY_VERIFY(!weather.busy() && !wildlife.busy());
        QCOMPARE(service.asked.filter("/forecast").size(), 1);
        QCOMPARE(service.asked.filter("/archive").size(), 1);
        QCOMPARE(service.asked.filter("/wild").size(), 1);
        QVERIFY(!wildlife.problem().isEmpty());
        QVERIFY(!QFile::exists(service.wildPaths(dir.path()).cache));
        QCOMPARE(service.asked.size(), 3);
    }

    void weatherAsksOnlyOnceATownIsPicked() {
        QTemporaryDir dir;
        FakeWeather service;
        {
            Weather weather(service.paths(dir.path()));
            weather.refresh(true);
            QTest::qWait(100);
            QVERIFY(service.asked.isEmpty());

            weather.search("Test by&x=1");
            QTRY_COMPARE(weather.found().size(), 2);
            QVERIFY2(service.asked.first().contains("Test%20by%26x%3D1"), qPrintable(service.asked.first()));
            weather.choose(weather.found().first().toMap());
            QTRY_VERIFY(!weather.climate().isEmpty() && !weather.days().isEmpty());
            QCOMPARE(weather.days().size(), 7);
            QCOMPARE(weather.rainBefore(), 14.0);
            // Hours from the start of today; what the answer lacks is left out.
            QCOMPARE(weather.hours().size(), 7 * 24);
            QCOMPARE(weather.hours().first().toMap().value("time").toDouble(), weather.days().first().toMap().value("date").toDouble());
            QVERIFY(!weather.hours().first().toMap().value("light").toBool());
            QCOMPARE(weather.days().first().toMap().value("humidity").toDouble(), 70.0);
            QVERIFY(!weather.days().first().toMap().contains("uv"));
            QCOMPARE(weather.climate().value("lastFrost").toInt(), 100);
            QVERIFY(!weather.imperial());
            // Rounded before it is sent.
            QVERIFY(service.asked.last().contains("latitude=55.12&longitude=10.99"));
        }
        // The next start reads what was kept and asks for nothing.
        const int before = service.asked.size();
        Weather again(service.paths(dir.path()));
        again.setForeground(true);
        QCOMPARE(again.place().value("name").toString(), QString("Testby"));
        QCOMPARE(again.days().size(), 7);
        QCOMPARE(again.climate().value("lastFrost").toInt(), 100);
        QTest::qWait(100);
        QCOMPARE(service.asked.size(), before);

        // A bad answer is said, and what was held stays.
        service.broken = true;
        again.refresh(true);
        QTRY_VERIFY(!again.problem().isEmpty());
        QCOMPARE(again.days().size(), 7);
        again.forget();
        QVERIFY(again.days().isEmpty());
        QVERIFY(!QFile::exists(dir.path() + "/config/place.json"));
        QVERIFY(!QFile::exists(dir.path() + "/cache/weather.json"));
    }

    void pictures() {
        QTemporaryDir dir;
        FakeWeather service;
        PhotoNetwork network(service);
        Photos photos(dir.path(), &network);
        QSignalSpy ready(&photos, &Photos::ready);
        for (const auto url : {"http://static.inaturalist.org/photo", "https://upload.wikimedia.org.invalid/photo",
                               "https://user@upload.wikimedia.org/photo", "file:///photo", "https://upload.wikimedia.org:444/photo"})
            photos.show(QString("photo:") + url);
        QCOMPARE(network.sent.size(), 0);
        ready.clear();
        photos.show("wiki:Test bird");
        photos.show("wiki:Test bird");
        QTRY_COMPARE(ready.size(), 2);
        QCOMPARE(service.asked, QStringList({"/api/rest_v1/page/summary/Test_bird", "/photo"}));
        QCOMPARE(network.sent.first().url().host(), "en.wikipedia.org");
        QVERIFY(network.sent.last().rawHeader("User-Agent").startsWith("Almanac/"));
        QVERIFY(network.sent.last().rawHeader("User-Agent").endsWith(" (+https://github.com/baldurkilgannon/almanac)"));
        QCOMPARE(ready.first()[2].toString(), "https://en.wikipedia.org/wiki/Bird");
        const auto bytes = QByteArray::fromBase64(ready.first()[1].toByteArray().split(',').last());
        QCOMPARE(QImage::fromData(bytes).size(), QSize(640, 300));
        Photos again(dir.path(), &network);
        QSignalSpy cached(&again, &Photos::ready);
        again.show("wiki:Test bird");
        QCOMPARE(cached.size(), 1);
        QCOMPARE(network.sent.size(), 2);
        for (const auto key : {"wiki:No picture", "wiki:Bad link", "photo:https://static.inaturalist.org/redirect",
                               "photo:https://static.inaturalist.org/downgrade", "photo:https://static.inaturalist.org/invalid",
                               "photo:https://static.inaturalist.org/large", "photo:https://static.inaturalist.org/other"}) {
            ready.clear();
            const auto before = network.sent.size();
            photos.show(key);
            QTRY_COMPARE(ready.size(), 1);
            QVERIFY(ready.first()[1].toString().isEmpty());
            photos.show(key);
            QCOMPARE(ready.size(), 2);
            QCOMPARE(network.sent.size(), before + 1);
        }
        QFile old(dir.filePath("old"));
        QVERIFY(old.open(QIODevice::WriteOnly));
        QVERIFY(old.resize(40000000));
        QVERIFY(old.setFileTime(QDateTime::currentDateTime().addDays(-1), QFileDevice::FileModificationTime));
        old.close();
        ready.clear();
        photos.show("photo:https://inaturalist-open-data.s3.amazonaws.com/safe");
        QTRY_COMPARE(ready.size(), 1);
        QVERIFY(!ready.first()[1].toString().isEmpty());
        QVERIFY(!old.exists());
    }

    void wildlifeAsksOnlyOnceTurnedOn() {
        QTemporaryDir dir;
        FakeWeather service;
        Weather weather(service.paths(dir.path()));
        weather.choose({{"name", "Testby"}, {"latitude", 55.12345}, {"longitude", 10.98765}});
        QTRY_VERIFY(!weather.climate().isEmpty() && !weather.busy());
        service.asked.clear();
        {
            Wildlife wildlife(&weather, service.wildPaths(dir.path()));
            wildlife.refresh();
            wildlife.describe(7);
            QTest::qWait(100);
            QVERIFY(service.asked.isEmpty());

            wildlife.setOn(true);
            QTRY_COMPARE(wildlife.others().size(), 1);
            QCOMPARE(service.asked.size(), 4);
            // Rounded to a tenth of a degree before it is sent.
            for (const QString &line : service.asked)
                QVERIFY2(line.contains("lat=55.1&lng=11.0&"), qPrintable(line));
            // The one without an English name is left out.
            QCOMPARE(wildlife.birds().size(), 2);
            QCOMPARE(wildlife.birds().at(0).toMap().value("name").toString(), QString("Test gull"));
            QVERIFY(!wildlife.birds().at(0).toMap().value("special").toBool());
            QVERIFY(wildlife.birds().at(1).toMap().value("special").toBool());

            QSignalSpy told(&wildlife, &Wildlife::told);
            wildlife.describe(7);
            QTRY_COMPARE(told.size(), 1);
            QCOMPARE(told[0][1].toString(), QString("The test gull is a bird & lives by the sea in many countries of the world."));
            QCOMPARE(told[0][2].toString(), QString("Test gull"));
            QCOMPARE(told[0][3].toMap()["credit"].toString(), "Test & <credit>");
            QCOMPARE(told[0][3].toMap()["url"].toString(), "https://static.inaturalist.org/photo");
            wildlife.describe(8);
            QTRY_COMPARE(told.size(), 2);
            QVERIFY(told[1][3].toMap().isEmpty());
        }
        // The next start reads what was kept; another town asks again.
        service.asked.clear();
        Wildlife again(&weather, service.wildPaths(dir.path()));
        QCOMPARE(again.birds().size(), 2);
        again.refresh();
        QTest::qWait(100);
        QVERIFY(service.asked.isEmpty());
        weather.choose({{"name", "Elsewhere"}, {"latitude", 40.0}, {"longitude", -75.0}});
        QVERIFY(again.birds().isEmpty());
        service.broken = false;
        again.refresh();
        QTRY_COMPARE(again.birds().size(), 2);
        QTRY_VERIFY(!again.busy());
        again.setOn(false);
        QVERIFY(again.birds().isEmpty());
        QVERIFY(!QFile::exists(dir.path() + "/cache/wildlife.json"));
    }

    void tidesAskOnlyWhenOnAndInView() {
        QTemporaryDir dir;
        FakeWeather service;
        Weather weather(service.paths(dir.path()));
        weather.choose({{"name", "Testby"}, {"country", "US"}, {"latitude", 38.8894}, {"longitude", -77.0352}});
        QTRY_VERIFY(!weather.busy());
        {
            Tides tides(&weather, service.tidePaths(dir.path()));
            tides.view(true);
            QTest::qWait(50);
            QVERIFY(service.asked.filter("/noaa").isEmpty() && tides.station().isEmpty());
            tides.setOn(true);
            QCOMPARE(tides.source(), QString("NOAA"));
            QCOMPARE(tides.station()["id"].toString(), QString("8594900"));
            QTRY_VERIFY(!tides.tides().isEmpty());
            // The station's number goes out, not where the town is.
            QCOMPARE(service.asked.filter("/noaa").size(), 1);
            QVERIFY(service.asked.last().contains("station=8594900") && !service.asked.last().contains("38.") && !service.asked.last().contains("77."));
            tides.refresh();
            QVERIFY(!tides.busy());
        }
        {
            // Kept for next time, and for that station only.
            Tides tides(&weather, service.tidePaths(dir.path()));
            QCOMPARE(tides.tides().size(), 40);
            tides.view(true);
            QVERIFY(!tides.busy());
            tides.search("san fran");
            QVERIFY(!tides.found().isEmpty());
            service.broken = true;
            tides.pick(tides.found().first().toMap()["id"].toString());
            QVERIFY(tides.tides().isEmpty() && tides.picked());
            QTRY_VERIFY(tides.failed());
            tides.refresh();
            QVERIFY(!tides.busy());
            service.broken = false;
            tides.pick({});
            QCOMPARE(tides.station()["id"].toString(), QString("8594900"));
            QTRY_VERIFY(!tides.tides().isEmpty());
            // Out of view, a new town isn't asked about.
            tides.view(false);
            const auto before = service.asked.filter("/marine").size();
            weather.choose({{"name", "Coast"}, {"country", "DK"}, {"latitude", 55.1234}, {"longitude", 10.9876}});
            QCOMPARE(tides.source(), QString("Open-Meteo"));
            QTest::qWait(50);
            QCOMPARE(service.asked.filter("/marine").size(), before);
            tides.view(true);
            QTRY_VERIFY(!tides.tides().isEmpty());
            QVERIFY(service.asked.filter("/marine").last().contains("latitude=55.12&longitude=10.99"));
            QVERIFY(!tides.inland());
            weather.choose({{"name", "Dry"}, {"country", "XX"}, {"latitude", 1}, {"longitude", 25}});
            QTRY_VERIFY(tides.inland());
            QVERIFY(!tides.failed());
            tides.setOn(false);
            QVERIFY(tides.source().isEmpty() && !QFile::exists(dir.path() + "/cache/tides.json"));
        }
    }

    void tidesAreReadRight() {
        const auto list = Tides::predictions(R"({"predictions":[{"t":"2026-12-28 03:58","v":"-0.1","type":"L"},{"t":"2026-12-28 10:02","v":"0.9","type":"H"},{"t":"bad","v":"1","type":"H"},{"t":"2026-12-28 12:00","v":"x","type":"H"}]})");
        QCOMPARE(list.size(), 2);
        QCOMPARE(list[0].toMap()["time"].toDouble(), double(QDateTime(QDate(2026, 12, 28), QTime(3, 58), QTimeZone::UTC).toMSecsSinceEpoch()));
        QVERIFY(!list[0].toMap()["high"].toBool() && list[1].toMap()["high"].toBool());
        QVERIFY(Tides::predictions(R"({"error":{"message":"No data"}})").isEmpty());
        // A twelve hour wave whose top falls between two hours.
        QStringList times, levels;
        for (int i = 0; i < 24; ++i) {
            times << QString("\"2026-12-28T%1:00\"").arg(i, 2, 10, QChar('0'));
            levels << QString::number(2 * std::sin((i - 0.4) * M_PI / 6), 'f', 5);
        }
        bool sea = false;
        const auto turns = Tides::turns(("{\"hourly\":{\"time\":[" + times.join(',') + "],\"sea_level_height_msl\":[" + levels.join(',') + "]}}").toUtf8(), &sea);
        QVERIFY(sea);
        QCOMPARE(turns.size(), 4);
        const double start = QDateTime(QDate(2026, 12, 28), QTime(0, 0), QTimeZone::UTC).toMSecsSinceEpoch();
        QVERIFY(turns[0].toMap()["high"].toBool() && !turns[1].toMap()["high"].toBool());
        QVERIFY(qAbs(turns[0].toMap()["time"].toDouble() - start - 3.4 * 3600000) < 120000);
        QVERIFY(qAbs(turns[0].toMap()["height"].toDouble() - 2) < 0.01);
        QVERIFY(Tides::turns("<html>", &sea).isEmpty() && sea);
        QVERIFY(Tides::turns(R"({"hourly":{"time":["2026-12-28T00:00"],"sea_level_height_msl":[null]}})", &sea).isEmpty() && !sea);
    }

    void seasonsAndReminders() {
        QTemporaryDir dir;
        const Outdoors::Paths paths{dir.path() + "/config/seasons.json", dir.path() + "/timer", dir.path() + "/reminders"};
        {
            Outdoors outdoors(paths);
            QVERIFY(outdoors.late());
            QVERIFY(outdoors.add("", "2027-01-01", "2027-02-01", false) == "wrong" && outdoors.add("Deer", "2027-02-01", "2027-01-01", false) == "wrong");
            QVERIFY(outdoors.add("Deer", "2027-02-30", "2027-03-01", false) == "wrong" && outdoors.add("Deer", "2027-01-01", "2029-01-01", false) == "wrong");
            QVERIFY(outdoors.add("Deer, bow", "2026-10-01", "2027-01-15", false).isEmpty() && outdoors.add("Trout", "2026-04-01", "2026-09-30", true).isEmpty());
            outdoors.setLate(false);
            QCOMPARE(outdoors.days("2026-12-28", "2027-01-15"), 18);
            QCOMPARE(outdoors.days("2026-12-28", "2026-12-28"), 0);
        }
        Outdoors outdoors(paths);
        QVERIFY(!outdoors.late());
        QCOMPARE(outdoors.seasons().size(), 2);
        QCOMPARE(outdoors.seasons()[0].toMap()["name"].toString(), QString("Trout"));
        QVERIFY(outdoors.seasons()[0].toMap()["fishing"].toBool());
        outdoors.remove(5);
        outdoors.remove(0);
        QCOMPARE(outdoors.seasons().size(), 1);

#ifndef Q_OS_WIN
        // At a time by the clock, with the words kept out of the command.
        const auto when = QDateTime(QDate(2026, 12, 29), QTime(6, 5), QTimeZone::UTC).toMSecsSinceEpoch();
        const auto words = Outdoors::reminder("omarchy-reminder-5m-1", when, "Water; $(id)", "/run/x");
        QVERIFY(words.contains("--on-calendar=2026-12-29 06:05:00 UTC") && words.contains("Water; $(id)"));
        QVERIFY(!words[words.indexOf("-c") + 1].contains("Water"));
        QSignalSpy reminded(&outdoors, &Outdoors::reminded);
        const double soon = QDateTime::currentMSecsSinceEpoch() + 3600000;
        outdoors.remind(soon, "Hoe");
        QTRY_COMPARE(reminded.size(), 1);
        QVERIFY(!reminded.takeFirst()[1].toBool() && QDir(paths.reminders).isEmpty());
        write(paths.timer, "#!/bin/bash\nprintf '%s\\n' \"$@\" > '" + dir.path().toUtf8() + "/called'\n");
        QFile::setPermissions(paths.timer, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
        outdoors.remind(soon, "Hoe");
        QTRY_COMPARE(reminded.size(), 1);
        QVERIFY(reminded.takeFirst()[1].toBool() && !QDir(paths.reminders).isEmpty());
        QVERIFY(lines(dir.path() + "/called") > 8);
        outdoors.remind(soon - 7200000, "Late");
        QVERIFY(!reminded.takeFirst()[1].toBool());
#endif
    }

    void dayInTheGardenAndTheField() {
        QTemporaryDir dir;
        QFile script(dir.path() + "/Check.mjs");
        QVERIFY(script.open(QIODevice::WriteOnly));
        script.write(R"(
import * as Day from 'qrc:/Day.mjs'
const HOUR = 3600000, near = (ms, hour, minute) => Math.abs(ms - Date.UTC(2026, 5, 21, hour, minute)) < 2.5 * 60000
export function changes() {
    // New York, autumn 2026: the day the clocks go back has an hour more, in spring one less.
    const place = { latitude: 40.7, longitude: -74 }
    for (const [start, hours] of [[Date.UTC(2026, 10, 1, 4), 25], [Date.UTC(2026, 2, 8, 5), 23]]) {
        const end = start + hours * HOUR
        // Move the place round the world until the moon rises in the hour that differs.
        let found = false
        for (let longitude = -180; longitude < 180; longitude += 2) {
            const there = { latitude: 40.7, longitude }, d = Day.day(start, there, end), plain = Day.day(start, there)
            if (d.moonrise >= end || (d.moonrise > 0 && d.moonrise < start)) return "outside"
            if (hours === 25 ? d.moonrise >= start + 24 * HOUR && !plain.moonrise : !d.moonrise && plain.moonrise >= end) found = true
        }
        if (!found) return "hour " + hours
    }
    return ""
}
export function sun() {
    // Greenwich at midsummer: up at 3:43 and down at 20:21, by the almanacs.
    const d = Day.day(Date.UTC(2026, 5, 21), { latitude: 51.48, longitude: 0 })
    if (!near(d.rise, 3, 43) || !near(d.set, 20, 21) || !(d.dawn < d.rise && d.dusk > d.set && d.noon > d.rise)) return "sun"
    const far = Day.day(Date.UTC(2026, 5, 21), { latitude: 78, longitude: 15 })
    if (far.rise !== 0 || far.set !== 0 || far.dawn !== 0) return "midnight sun"
    // Overhead and underfoot are half a lunar day apart.
    if (d.over && d.under && Math.abs(Math.abs(d.over - d.under) - 12.42 * HOUR) > 0.3 * HOUR) return "moon"
    const f = Day.feeding(d)
    if (f.length < 3 || f.some(x => x.to - x.from !== (x.major ? 2 : 1) * HOUR)) return "feeding"
    const plain = { rise: 6 * HOUR, set: 18 * HOUR, over: 12 * HOUR, under: 0, moonrise: 0, moonset: 0 }
    if (Day.rating(plain, 0.25) !== 1 || Day.rating(plain, 0.5) !== 3 || Day.rating(Object.assign({}, plain, { over: 6.5 * HOUR }), 0) !== 4) return "rating"
    return ""
})");
        script.close();
        QQmlEngine engine;
        const auto days = engine.importModule(dir.path() + "/Check.mjs");
        QVERIFY2(!days.isError(), qPrintable(days.toString()));
        QCOMPARE(days.property("sun").call().toString(), QString());
        QCOMPARE(days.property("changes").call().toString(), QString());

        QQmlComponent component(&engine);
        component.setData(R"(import QtQml
import 'qrc:/Outdoors.js' as Outdoors
QtObject { function check() {
    const HOUR = 3600000, day = { rise: 6 * HOUR, noon: 13 * HOUR, set: 20 * HOUR }
    const hours = (warm, wet) => Array.from({ length: 24 }, (_, i) => ({ time: i * HOUR, temperature: warm - Math.abs(i - 15), chance: wet === i ? 80 : 0 }))
    const w = (high, before, today, next) => Outdoors.watering(day, hours(high), high, before, today, next)
    if (w(28, 2, 0, 0).state !== "water" || w(28, 2, 0, 0).short !== 23 || w(28, 2, 8, 4).state !== "rain" || w(28, 24, 1, 1).state !== "enough" || w(2, 0, 0, 0).state !== "frozen" || w(10, 0, 0, 0).state !== "cool") return "state"
    // A forecast without rain still says when.
    const unknown = w(30, NaN, undefined, undefined)
    if (unknown.state !== "water" || !isNaN(unknown.short) || unknown.best.from !== 5.5 * HOUR || !(unknown.best.to >= 7 * HOUR && unknown.best.to <= 9.5 * HOUR) || !unknown.avoid || unknown.avoid.to > unknown.second.from || unknown.avoid.from < unknown.best.to || w(14, 0, 0, 0).avoid) return "times"
    const keys = (high, low, growing, wet, sow) => Outdoors.chores(day, hours(high, wet), high, low, growing, sow || [], []).map(c => c.key).join(" ")
    if (keys(28, 15, true, -1) !== "harvest prune shade hoe slugs") return keys(28, 15, true, -1)
    if (keys(5, 0, false, -1) !== "indoors") return keys(5, 0, false, -1)
    if (!keys(12, 1, true, -1, [1]).includes("sow") || !keys(12, 1, true, -1).includes("cover") || !keys(15, 9, true, 12).includes("beforeRain") || keys(15, 9, true, 6).includes("beforeRain")) return "chores"
    if (Outdoors.rows([{ from: 0, to: 5 }, { from: 3, to: 6 }, { from: 5, to: 9 }]).map(b => b.row).join("") !== "010") return "rows"
    const tides = [{ time: 0, height: 0 }, { time: 6, height: 2 }]
    if (Math.abs(Outdoors.height(tides, 3) - 1) > 1e-9 || Outdoors.height(tides, 6) !== 2 || !isNaN(Outdoors.height(tides, 7))) return "tide"
    const air = [0, 3, 6].map(i => ({ time: i * HOUR, pressure: 1010 - i }))
    if (Outdoors.pressure(air, 3 * HOUR) !== -6 || !isNaN(Outdoors.pressure([], 0))) return "pressure"
    const us = { country: "US", region: "Pennsylvania, United States" }
    if (Object.keys(Outdoors.AGENCIES).length !== 50 || Outdoors.agency(us, true) === Outdoors.agency(us, false) || Outdoors.agency({ country: "DK", region: "Georgia" }, false) !== "") return "agency"
    return ""
} })", {});
        std::unique_ptr<QObject> outdoors(component.create());
        QVERIFY2(outdoors, qPrintable(component.errorString()));
        QVariant result;
        QMetaObject::invokeMethod(outdoors.get(), "check", Q_RETURN_ARG(QVariant, result));
        QCOMPARE(result.toString(), QString());
    }

    void skyAgreesWithTheAstronomy() {
        QTemporaryDir dir;
        QFile script(dir.path() + "/Check.mjs");
        QVERIFY(script.open(QIODevice::WriteOnly));
        script.write("import * as Sky from 'qrc:/Sky.mjs'\n"
                     "import * as A from 'qrc:/astro/lib/astronomy.mjs'\n"
                     "const seer = Sky.observer({ latitude: 38.58, longitude: -121.49 }), RAD = Math.PI / 180\n"
                     // The quick way of turning stars against the library's own, all over the sky and the year.
                     "export function worst() { let worst = 0; for (let i = 0; i < 60; i++) { const ms = Date.UTC(2026, 0, 1) + i * 6.1 * Sky.DAY, ra = i * 37 % 360, dec = -85 + i * 29 % 170\n"
                     "  const o = Sky.turner(ms, seer)(ra, dec), t = A.MakeTime(new Date(ms)), e = A.EquatorFromVector(A.RotateVector(A.Rotation_EQJ_EQD(t), A.VectorFromSphere(new A.Spherical(dec, ra, 1), t))), h = A.Horizon(t, seer, e.ra, e.dec)\n"
                     "  worst = Math.max(worst, Math.abs(o.up - h.altitude), Math.abs((o.way - h.azimuth + 540) % 360 - 180) * Math.cos(o.up * RAD)) } return worst }\n"
                     "export function eclipses() { return Sky.coming(Date.UTC(2026, 11, 28, 20), seer).filter(e => e.kind !== 'shower').map(e => e.kind + new Date(e.ms).toISOString().slice(0, 10)).join(' ') }\n"
                     "export function midsummer() { const n = Sky.night(Date.UTC(2026, 5, 21, 10), Sky.observer({ latitude: 69.6, longitude: 18.9 })); return n.set + n.dark + n.rise }\n");
        script.write(R"(
export function lensChecks() {
    for (const [w, h] of [[350, 850], [1164, 400]]) {
        for (const field of [12, 70, 100, 220]) {
            for (const up of [-60, -4, -3.99, 0, 3.99, 4, 90]) {
                const lens = Sky.lens(180, up, field, w, h), edge = Sky.horizon(lens, up, h)
                for (const x of [0, w / 2, w]) for (const y of [0, h / 2, h]) {
                    const at = lens.aim(x, y), p = lens.see(Sky.vector(at.up, at.way))
                    if (!p || Math.hypot(p.x - x, p.y - y) > 0.00001) return false
                    const inside = edge.radius ? Math.hypot(x - w / 2, y - edge.y) < edge.radius : y < edge.y
                    if (Math.abs(at.up) > 0.001 && (inside === edge.sky) !== (at.up > 0)) return false
                }
            }
        }
    }
    const east = Sky.vector(0, 90)
    return Sky.lens(0, 0, 220, 400, 300).see(east).x > 200 &&
           Sky.lens(180, 0, 220, 400, 300).see(east).x < 200
}
export function showerChecks() {
    const on = (y, m, d) => Sky.showers(new Date(y, m, d, 23).getTime()).map(s => s.key).join(" ")
    // Over New Year from both sides, two at once, and none in March.
    if (on(2026, 11, 30) !== "quadrantids" || on(2027, 0, 5) !== "quadrantids" || on(2026, 2, 1) !== "" || on(2026, 9, 21) !== "orionids") return false
    if (Sky.showers(new Date(2026, 7, 12, 23).getTime())[0].strength !== 1) return false
    const from = { up: 40, way: 100 }
    for (const side of [0, 90, 200]) if (Math.abs(Sky.apart(from, Sky.towards(Sky.beside(from, side, 25))) - 25) > 0.0001) return false
    return Sky.towards(Sky.beside(from, 0, 10)).up > 49.99 && Sky.towards(Sky.beside(from, 90, 10)).way > 100
}
export function riseChecks() {
    const noon = Date.UTC(2026, 5, 21, 12)
    for (const latitude of [-90, -55, 75, 90]) {
        const here = Sky.observer({ latitude, longitude: 0 })
        const sun = ms => Sky.where("Sun", ms, here).up
        const rise = Sky.rises(noon, sun)
        if (latitude === -55) {
            if (!(rise > noon && sun(rise - Sky.MINUTE) < 0 && sun(rise + Sky.MINUTE) > 0)) return false
        } else if (rise || (sun(noon) > 0) !== (latitude > 0)) return false
    }
    return Sky.rises(noon, ms => ms - noon - 17 * Sky.MINUTE) === noon + 17 * Sky.MINUTE
}
)");
        script.close();
        QJSEngine engine;
        const QJSValue check = engine.importModule(script.fileName());
        QVERIFY2(!check.isError(), qPrintable(check.toString()));
        QCOMPARE(check.property("lensChecks").call().toString(), QString("true"));
        QCOMPARE(check.property("riseChecks").call().toString(), QString("true"));
        QCOMPARE(check.property("showerChecks").call().toString(), QString("true"));
        QVERIFY(check.property("worst").call().toNumber() < 0.0001);
        QCOMPARE(check.property("eclipses").call().toString(), QString("lunar2028-01-12 solar2029-01-14"));
        QCOMPARE(check.property("midsummer").call().toNumber(), 0.0);
    }

    void everyPictureIsWhole() {
        QQmlEngine engine;
        QQmlComponent component(&engine);
        component.setData("import QtQml\nimport 'qrc:/'\nimport 'qrc:/Pixels.js' as Pixels\nQtObject {\n"
                          "id: root\nproperty Glossary g: Glossary {}\n"
                          "function problems() { const bad = [];\n"
                          "if (Pixels.NAMES.length !== new Set(Pixels.NAMES).size) bad.push('twice');\n"
                          "['sun', 'partly', 'cloud', 'fog', 'rain', 'snow', 'storm'].forEach(w => { if (!Pixels.NAMES.includes('weather_' + w)) bad.push(w) });\n"
                          "for (const c in Pixels.CLASSES) if (!Pixels.NAMES.includes(Pixels.CLASSES[c])) bad.push(c);\n"
                          "Pixels.KINDS.forEach(k => { if (!Pixels.NAMES.includes(k[0])) bad.push('kind ' + k[0]) });\n"
                          "g.entries.forEach(e => { if (e.icon && !Pixels.NAMES.includes(e.icon)) bad.push(e.key) });\n"
                          "return bad.join(', ') }\n"
                          "function rows() { return Math.ceil(Pixels.NAMES.length / 8) }\n"
                          "function kinds() { return [['Barn Owl', 'Aves'], ['American Crow', 'Aves'], ['White-crowned Sparrow', 'Aves'], ['House Sparrow', 'Aves'], ['Western Tiger Swallowtail', 'Insecta'], ['Coyote', 'Mammalia'], ['Hawk Moth', 'Insecta'], ['Sea Otter', 'Mammalia'], ['Common Raccoon', 'Mammalia']].map(a => Pixels.animal(a[0], a[1])).join(' ') } }", {});
        std::unique_ptr<QObject> pictures(component.create());
        QVERIFY2(pictures, qPrintable(component.errorString()));
        QVariant result;
        QMetaObject::invokeMethod(pictures.get(), "problems", Q_RETURN_ARG(QVariant, result));
        QCOMPARE(result.toString(), QString());
        QMetaObject::invokeMethod(pictures.get(), "kinds", Q_RETURN_ARG(QVariant, result));
        QCOMPARE(result.toString(), QString("owl crow sparrow sparrow butterfly coyote butterfly otter raccoon"));
        // A place on the sheet for every name.
        QMetaObject::invokeMethod(pictures.get(), "rows", Q_RETURN_ARG(QVariant, result));
        QCOMPARE(QImage(":/pixels.png").size(), QSize(512, 64 * result.toInt()));
    }

    void gardenJobsReachOverNewYear() {
        QQmlEngine engine;
        QQmlComponent component(&engine);
        component.setData("import QtQml\nimport 'qrc:/Garden.js' as Garden\nQtObject {\n"
                          "function jobs(now, last) { return Garden.jobs(now, { lastFrost: last, firstFrost: 330 }, 0).map(j => j.job + '-' + j.key).join(' ') }\n}", {});
        std::unique_ptr<QObject> garden(component.create());
        QVERIFY2(garden, qPrintable(component.errorString()));
        const auto jobs = [&](const QDate &day, int last) {
            QVariant result;
            QMetaObject::invokeMethod(garden.get(), "jobs", Q_RETURN_ARG(QVariant, result),
                                      Q_ARG(QVariant, double(QDateTime(day, QTime(12, 0)).toMSecsSinceEpoch())), Q_ARG(QVariant, last));
            return result.toString();
        };
        // Last frost 1 March: peppers are started ten weeks before, in December.
        QVERIFY(jobs(QDate(2026, 12, 25), 60).contains("start-pepper"));
        // First frost 26 November: garlic goes in until four weeks after.
        QVERIFY(jobs(QDate(2026, 12, 20), 100).contains("plant-garlic"));
        QVERIFY(!jobs(QDate(2027, 1, 5), 100).contains("plant-garlic"));
        QVERIFY(jobs(QDate(2027, 4, 20), 100).contains("plant-tomato"));
    }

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

    void everyFontIsThere() {
        for (const auto &family : Look::titleFonts() + Look::textFonts() + QStringList{"Noto Sans Symbols", "Noto Sans Symbols 2"})
            if (family != "monospace")
                QVERIFY2(QFontDatabase::families().contains(family), qPrintable(family));
    }

    void signsAreDrawnInEveryFont() {
        const QString signs = QString::fromUtf8("♈♉♊♋♌♍♎♏♐♑♒♓☉☽☿♀♂♃♄♅♆♇←↑→↓−°ÆØÅæøå");
        for (const auto &family : Look::titleFonts() + Look::textFonts()) {
            // The desktop's font is the desktop's own affair; Title.qml gives Manaspace only what it has.
            if (family == "monospace" || family == "Manaspace")
                continue;
            QTextLayout layout(signs, QFont(family, 14));
            layout.beginLayout();
            layout.createLine();
            layout.endLayout();
            for (const auto &run : layout.glyphRuns())
                QVERIFY2(!run.glyphIndexes().contains(0), qPrintable(family + " leaves blanks, from " + run.rawFont().familyName()));
        }
    }

    void cropAdviceCrossesTheFrost() {
        QQmlEngine engine;
        QQmlComponent component(&engine, QUrl("qrc:/Glossary.qml"));
        std::unique_ptr<QObject> words(component.create());
        QVERIFY2(words, qPrintable(component.errorString()));
        const auto advice = [&](const QVariantMap &crop) {
            QVariant entry;
            QMetaObject::invokeMethod(words.get(), "plant", Q_RETURN_ARG(QVariant, entry), Q_ARG(QVariant, crop));
            return (entry.canConvert<QJSValue>() ? entry.value<QJSValue>().toVariant() : entry).toMap()["text"].toString();
        };
        QCOMPARE(advice({{"key", "potato"}, {"plant", QVariantList{"L", -3, 2}}}), QString("Plant from 3 weeks before the last spring frost to 2 weeks after."));
        QCOMPARE(advice({{"key", "garlic"}, {"plant", QVariantList{"F", -2, 4}}}), QString("Plant from 2 weeks before the first autumn frost to 4 weeks after."));
        QCOMPARE(advice({{"key", "lettuce"}, {"sow", QVariantList{"L", -5, 2}}}), QString("Sow outside from 5 weeks before the last spring frost to 2 weeks after."));
        QCOMPARE(advice({{"key", "pea"}, {"sow", QVariantList{"L", -6, -2}}}), QString("Sow outside 2–6 weeks before the last spring frost."));
    }

    void decksCanWordCardsTheirOwnWay() {
        QTemporaryDir dir;
        QVERIFY(makeDeck(dir.path() + "/own", R"({"schemaVersion":1,"name":"Own","readings":{"major-00.up.text":" Mine. ","major-00.up.text.more":"x","../x":"y","cups-01.down.ask":7}})"));
        const QVariantMap readings = Decks::read(dir.path() + "/own").value("readings").toMap();
        QCOMPARE(readings.size(), 1);
        QCOMPARE(readings.value("major-00.up.text").toString(), QString("Mine."));
        Desktop desktop;
        Backend backend(desktop.paths());
        QCOMPARE(backend.cardTexts().value("major-00.name").toString(), QString("The Fool"));
        QVERIFY(!backend.cardTexts().contains("tab"));
    }

    void dictionaryHoldsTogether() {
        QQmlEngine engine;
        QQmlComponent component(&engine);
        component.setData("import QtQml\nimport 'qrc:/'\nimport 'qrc:/Tarot.js' as Tarot\nimport 'qrc:/Year.js' as Year\nQtObject {\n"
                          "id: root\nproperty Glossary g: Glossary {}\nproperty Cards c: Cards { dictionary: root.g }\n"
                          "function problems() { const bad = [], seen = {};\n"
                          "g.entries.forEach(e => { if (seen[e.key]) bad.push('twice ' + e.key); seen[e.key] = 1;\n"
                          "  if (!g.groups.some(x => x.key === e.group) || !e.name || !e.wiki || e.text.length < 20) bad.push(e.key) });\n"
                          "Year.upcoming(Date.now(), false, 500).concat(Year.upcoming(Date.now(), true, 500)).forEach(e => { if (!seen[e.key]) bad.push('no ' + e.key) });\n"
                          "Year.HOLIDAYS.concat(Year.SEASONS.map(s => ({ key: s }))).forEach(h => { if (!seen[h.key]) bad.push('no ' + h.key) });\n"
                          "Tarot.ids().forEach(id => { if (c.about(id).includes('undefined') || c.about(id).length < 40 || c.links(id).some(l => !l.name || !seen[l.key]) || Tarot.article(id).includes('undefined')) bad.push(id) });\n"
                          "return bad.join(', ') }\n"
                          "function links(id) { return c.links(id).map(l => l.name).join(' ') }\n"
                          "function link(title) { return g.link(title) } }", {});
        std::unique_ptr<QObject> words(component.create());
        QVERIFY2(words, qPrintable(component.errorString()));
        QVariant result;
        QMetaObject::invokeMethod(words.get(), "problems", Q_RETURN_ARG(QVariant, result));
        QCOMPARE(result.toString(), QString());
        const auto ask = [&](const char *function, const char *argument) {
            QMetaObject::invokeMethod(words.get(), function, Q_RETURN_ARG(QVariant, result), Q_ARG(QVariant, QString(argument)));
            return result.toString();
        };
        // As the Golden Dawn had them.
        QCOMPARE(ask("links", "pentacles-08"), QString("Pentacles Sun Virgo"));
        QCOMPARE(ask("links", "wands-02"), QString("Wands Mars Aries"));
        QCOMPARE(ask("links", "cups-10"), QString("Cups Mars Pisces"));
        QCOMPARE(ask("links", "swords-13"), QString("Swords Court cards Air"));
        QCOMPARE(ask("links", "major-11"), QString("Major arcana Libra"));
        QCOMPARE(ask("link", "All Saints' Day/x?y"), QString("https://en.wikipedia.org/wiki/All_Saints'_Day%2Fx%3Fy"));
    }

    void birthMoments() {
        QTemporaryDir dir;
        FakeWeather service;
        Charts charts(service.chartPaths(dir.path()));
        const QVariantMap copenhagen{{"zone", "Europe/Copenhagen"}, {"latitude", 55.5}, {"longitude", 12.25}};
        const auto utc = [&](const char *date, const char *time, const QVariantMap &place) {
            const QVariantMap answer = charts.moment(date, time, place, false);
            return answer.contains("problem") ? answer.value("problem").toString()
                                              : QDateTime::fromMSecsSinceEpoch(qint64(answer.value("ms").toDouble()), QTimeZone::UTC).toString("yyyy-MM-dd HH:mm");
        };
        QCOMPARE(utc("1990-7-1", "14:30", copenhagen), QString("1990-07-01 12:30"));
        QCOMPARE(utc("1990-01-01", "", copenhagen), QString("1990-01-01 11:00"));
        // Each town's own noon, 49 minutes before London's.
        QCOMPARE(utc("1850-03-01", "12:00", copenhagen), QString("1850-03-01 11:11"));
        // New York's clocks changed over in November 1883.
        const QVariantMap newYork{{"zone", "America/New_York"}, {"latitude", 40.7}, {"longitude", -74.0}};
        QCOMPARE(utc("1885-06-01", "12:00", newYork), QString("1885-06-01 17:00"));
        QCOMPARE(utc("1880-06-01", "12:00", newYork), QString("1880-06-01 16:56"));
        // Summer time began in February in 1975, lasted all year in the war, and
        // Britain kept it through the winter of 1969.
        QCOMPARE(utc("1975-03-01", "12:00", newYork), QString("1975-03-01 16:00"));
        QCOMPARE(utc("1943-01-15", "12:00", newYork), QString("1943-01-15 16:00"));
        QCOMPARE(utc("1969-01-15", "12:00", {{"zone", "Europe/London"}, {"latitude", 51.5}, {"longitude", -0.1}}), QString("1969-01-15 11:00"));
        // Rome's own time held for the whole country until 1893.
        QCOMPARE(utc("1880-06-01", "12:00", {{"zone", "Europe/Rome"}, {"latitude", 41.9}, {"longitude", 12.5}}), QString("1880-06-01 11:10"));
        QCOMPARE(utc("1990-01-01", "12:00", {{"zone", "UTC"}, {"latitude", 0.0}, {"longitude", 30.0}}), QString("1990-01-01 12:00"));
        // Clocks went from 2 to 3 that night.
        QCOMPARE(utc("2024-03-31", "02:30", copenhagen), QString("zone"));
        QCOMPARE(utc("1990-02-30", "", copenhagen), QString("date"));
        QCOMPARE(utc("1599-12-31", "", copenhagen), QString("date"));
        QCOMPARE(utc("1990-01-01", "25:00", copenhagen), QString("time"));
        QCOMPARE(utc("1990-01-01", "", {{"zone", "Europe/Copenhagen"}, {"latitude", QVariant()}, {"longitude", 1.0}}), QString("place"));
        QCOMPARE(utc("1990-01-01", "", {{"zone", "Nowhere/Land"}, {"latitude", 1.0}, {"longitude", 1.0}}), QString("place"));
        QCOMPARE(charts.moment("1899-12-31", "", copenhagen, true).value("problem").toString(), QString("date"));

        // Newton's Christmas birthday is 4 January today; a preferred date wins, and a bare year is no date.
        const auto claim = [](const char *rank, const char *time, int precision, const char *calendar) {
            return QString("{'rank':'%1','mainsnak':{'datavalue':{'value':{'time':'+%2T00:00:00Z','precision':%3,'calendarmodel':'http://www.wikidata.org/entity/%4'}}}}")
                .arg(rank, time).arg(precision).arg(calendar);
        };
        const auto claims = [](const QStringList &list) {
            return QString("{'claims':{'P569':[%1]}}").arg(list.join(',')).replace(QChar(39), QChar(34)).toUtf8();
        };
        QCOMPARE(Charts::birthDate(claims({claim("normal", "1700-01-01", 11, "Q1985727"), claim("preferred", "1642-12-25", 11, "Q1985786")})), QDate(1643, 1, 4));
        QVERIFY(!Charts::birthDate(claims({claim("normal", "1700-00-00", 9, "Q1985727"), claim("deprecated", "1700-01-01", 11, "Q1985727")})).isValid());
        QVERIFY(!Charts::birthDate("<html>").isValid());
    }

    void peopleAreKeptPrivately() {
        QTemporaryDir dir;
        FakeWeather service;
        const Charts::Paths paths = service.chartPaths(dir.path());
        const QVariantMap place{{"name", "Testby"}, {"zone", "Europe/Copenhagen"}, {"latitude", 55.5}, {"longitude", 12.25}};
        // Saved once without coordinates, as an early version of the plugin did.
        QDir().mkpath(dir.path() + "/state");
        QVERIFY(write(paths.birth, R"({"date":"1990-04-01","time":"14:30","timeKnown":true,"place":"Testby","latitude":null,"longitude":null,"ms":1,"sunSign":"aries"})"));
        Charts charts(paths);
        QCOMPARE(charts.people().size(), 1);
        QVERIFY(!charts.people().first().toMap().value("complete").toBool());

        QCOMPARE(charts.save({{"id", "you"}, {"date", "1990-04-01"}, {"time", "14:30"}, {"place", place}, {"sunSign", "aries"}}).value("id").toString(), QString("you"));
        QVERIFY(charts.people().first().toMap().value("complete").toBool());
        // What the plugin reads: every key it checks, as a number where it wants one.
        QFile birth(paths.birth);
        QVERIFY(birth.open(QIODevice::ReadOnly));
        const QJsonObject saved = QJsonDocument::fromJson(birth.readAll()).object();
        QVERIFY(saved.value("ms").isDouble() && saved.value("latitude").isDouble() && saved.value("longitude").isDouble());
        QCOMPARE(saved.value("zone").toString(), QString("Europe/Copenhagen"));
        QCOMPARE(saved.value("sunSign").toString(), QString("aries"));
        QCOMPARE(saved.value("ms").toDouble(), double(QDateTime(QDate(1990, 4, 1), QTime(12, 30), QTimeZone::UTC).toMSecsSinceEpoch()));

        QCOMPARE(charts.save({{"name", " "}, {"date", "1990-04-01"}, {"place", place}}).value("problem").toString(), QString("name"));
        const QString id = charts.save({{"name", "Zoe"}, {"date", "1991-01-02"}, {"time", ""}, {"place", place}}).value("id").toString();
        QVERIFY(!id.isEmpty());
#ifndef Q_OS_WIN
        const auto mode = QFile::permissions(paths.people);
        QVERIFY(!(mode & (QFile::ReadGroup | QFile::ReadOther)));
#endif

        // Nothing has gone anywhere so far; a search sends the name and only that.
        QVERIFY(service.asked.isEmpty());
        charts.search("ada -haswbstatement:P31=Q9 test");
        QTRY_COMPARE(charts.found().size(), 2);
        QCOMPARE(charts.found().first().toMap().value("name").toString(), QString("Ada Test"));
        QVERIFY(!service.asked.first().contains("Q9") || !service.asked.first().contains("P31%3DQ9"));
        QSignalSpy added(&charts, &Charts::added);
        charts.add("Q2");
        QTRY_COMPARE(charts.trouble(), QString("young"));
        charts.add("Q1");
        QTRY_COMPARE(added.size(), 1);
        QCOMPARE(charts.people().size(), 3);

        Charts again(paths);
        QCOMPARE(again.people().size(), 3);
        QCOMPARE(again.people().at(1).toMap().value("name").toString(), QString("Ada Test"));
        QCOMPARE(again.people().at(1).toMap().value("date").toString(), QString("1815-12-10"));
        QVERIFY(again.people().at(1).toMap().value("complete").toBool());
        QVERIFY(again.remove(id));
        QVERIFY(again.remove("Q1"));
        QCOMPARE(again.people().size(), 1);
        QTRY_COMPARE(charts.people().size(), 1);
        service.broken = true;
        charts.search("anyone");
        QTRY_COMPARE(charts.trouble(), QString("network"));
    }

    void compatibilityHoldsTogether() {
        QQmlEngine engine;
        QQmlComponent component(&engine);
        component.setData("import QtQml\nimport 'qrc:/'\nimport 'qrc:/astro/Synastry.mjs' as Y\nimport 'qrc:/astro/Chart.mjs' as C\nQtObject {\n"
                          "property Pairs p: Pairs {}\n"
                          "function chart(ms, time) { return C.natal({ ms: ms, latitude: 40, longitude: 10, timeKnown: time }) }\n"
                          "function problems() { const bad = [];\n"
                          "for (const k in Y.PAIRS) if (!p.texts[k] || !p.texts[k].easy || !p.texts[k].hard) bad.push(k);\n"
                          "for (const k in p.texts) if (!Y.PAIRS[k]) bad.push('extra ' + k);\n"
                          "for (const s of Y.SIDES) if (!p.sides[s]) bad.push(s);\n"
                          "const a = chart(Date.UTC(1990, 4, 1), true), b = chart(Date.UTC(1985, 10, 20), true), c = chart(Date.UTC(1985, 10, 20), false);\n"
                          "const key = x => [x.pair, x.name, x.tone].join();\n"
                          "if (Y.aspects(a, b).map(key).sort().join() !== Y.aspects(b, a).map(key).sort().join()) bad.push('not the same both ways');\n"
                          "if (Y.aspects(a, c).some(x => x.b === 'Moon' || x.b === 'Ascendant')) bad.push('guesses at a time');\n"
                          "if (Y.levels(a, c, Y.aspects(a, c)).find(l => l.side === 'feeling').level !== 0) bad.push('rates warmth without a time');\n"
                          "if (Y.aspects(a, b, true).some(x => 'spark' in Y.PAIRS[x.pair]) || Y.levels(a, b, [], true).length !== 3) bad.push('attraction and a child');\n"
                          "return bad.join(', ') } }", {});
        std::unique_ptr<QObject> pairs(component.create());
        QVERIFY2(pairs, qPrintable(component.errorString()));
        QVariant result;
        QMetaObject::invokeMethod(pairs.get(), "problems", Q_RETURN_ARG(QVariant, result));
        QCOMPARE(result.toString(), QString());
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
    void translatorFallsBackToEnglish() {
        QTemporaryDir dir;
        Translator translator(dir.path() + "/language", dir.path());
        QCOMPARE(translator.language(), QString("en"));
        QVERIFY(translator.translate("Main", "Save").isNull());
    }

    void translatorFollowsTheLanguageFile() {
        QTemporaryDir dir;
        QVERIFY(write(dir.path() + "/language", "pt-BR\n"));
        QVERIFY(write(dir.path() + "/pt.json", R"({"Save": "Guardar", "Open": "Abrir"})"));
        QVERIFY(write(dir.path() + "/pt-BR.json", R"({"Save": "Salvar"})"));

        Translator translator(dir.path() + "/language", dir.path());
        QCOMPARE(translator.language(), QString("pt-BR"));
        QCOMPARE(translator.translate("Main", "Save"), QString("Salvar"));
        QCOMPARE(translator.translate("Main", "Open"), QString("Abrir"));
        QVERIFY(translator.translate("Main", "Quit").isNull());
    }

    void translatorSeesAFirstPick() {
        // Before the first pick there is no ~/.config/omarchy to watch.
        QTemporaryDir dir;
        QVERIFY(write(dir.path() + "/da.json", R"({"Save": "Gem"})"));
        Translator translator(dir.path() + "/omarchy/language", dir.path());
        QVERIFY(QDir(dir.path()).mkpath("omarchy"));
        QVERIFY(write(dir.path() + "/omarchy/language", "da\n"));
        QTRY_COMPARE(translator.translate("Main", "Save"), QString("Gem"));
    }

    void translatorPicksPluralForms() {
        QTemporaryDir dir;
        QVERIFY(write(dir.path() + "/language", "ru\n"));
        QVERIFY(write(dir.path() + "/en.json", R"({"%n clips": {"one": "%n clip", "other": "%n clips"},
                                                   "%n files": {"one": "%n file", "other": "%n files"}})"));
        QVERIFY(write(dir.path() + "/ru.json", R"({"%n clips": {"one": "%n клип", "few": "%n клипа", "many": "%n клипов", "other": "%n клипа"}})"));

        Translator translator(dir.path() + "/language", dir.path());
        QCOMPARE(translator.translate("Main", "%n clips", nullptr, 21), QString("%n клип"));
        QCOMPARE(translator.translate("Main", "%n clips", nullptr, 22), QString("%n клипа"));
        QCOMPARE(translator.translate("Main", "%n clips", nullptr, 25), QString("%n клипов"));
        // An untranslated counted string falls back to English, with English rules.
        QCOMPARE(translator.translate("Main", "%n files", nullptr, 21), QString("%n files"));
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

    void englishCatalogListsEveryString() {
        // en.json is what translators work from: every text the sources
        // translate is in it, as itself or, when counted, as its English
        // plural forms, and nothing else is.
        const QString sources = QFileInfo(QFINDTESTDATA("../src/Main.qml")).absolutePath();
        QStringList problems;
        const QMap<QString, bool> used = translatables(sources, &problems);
        const QJsonObject english = readCatalog(sources + "/i18n/en.json");
        for (auto it = used.begin(); it != used.end(); ++it) {
            const QJsonValue value = english.value(it.key());
            if (value.isUndefined())
                problems << "missing from en.json: " + it.key();
            else if (it.value() && (value.toObject().keys() != QStringList{"one", "other"}
                                    || value.toObject().value("other").toString() != it.key()))
                problems << "counted, so needs its one and other forms: " + it.key();
            else if (!it.value() && value.toString() != it.key())
                problems << "should be itself: " + it.key();
        }
        for (const QString &key : english.keys())
            if (!used.contains(key))
                problems << "in en.json but no source translates it: " + key;
        QVERIFY2(problems.isEmpty(), qPrintable(problems.join('\n')));
    }

    void catalogsMatchTheEnglishOne() {
        // A catalog may lack a string (it shows in English meanwhile), but what
        // it has translates something in en.json, with the same placeholders,
        // and a counted string has every form its language uses.
        const QString folder = QFileInfo(QFINDTESTDATA("../src/i18n/en.json")).absolutePath();
        const QJsonObject english = readCatalog(folder + "/en.json");
        QStringList problems;
        for (const QFileInfo &file : QDir(folder).entryInfoList({"*.json"}, QDir::Files)) {
            const QString code = file.completeBaseName();
            const QJsonObject catalog = readCatalog(file.filePath());
            if (catalog.isEmpty())
                problems << code + ": not a JSON object, or empty";
            // Some languages reach a form only at a million ("many" in French).
            QSet<QString> categories{"other", Translator::pluralCategory(code, 1000000)};
            for (long long n = 0; n <= 1000; ++n)
                categories << Translator::pluralCategory(code, n);
            for (auto it = catalog.begin(); it != catalog.end(); ++it) {
                const QString where = code + ": " + it.key() + ": ";
                const QJsonValue source = english.value(it.key());
                if (source.isUndefined()) {
                    problems << where + "not in en.json";
                } else if (source.isString()) {
                    if (!it.value().isString() || it.value().toString().isEmpty())
                        problems << where + "needs a translation";
                    else if (placeholders(it.value().toString()) != placeholders(it.key()))
                        problems << where + "has other placeholders than the English";
                } else {
                    const QJsonObject forms = it.value().toObject();
                    const QStringList wanted = placeholders(source.toObject().value("other").toString());
                    for (const QString &category : categories)
                        if (forms.value(category).toString().isEmpty())
                            problems << where + "needs its " + category + " form";
                    // A form other than "other" may say its number in words.
                    for (auto form = forms.begin(); form != forms.end(); ++form) {
                        const QStringList has = placeholders(form.value().toString());
                        QStringList needed = wanted;
                        if (form.key() != "other")
                            needed.removeIf([&](const QString &p) { return p.endsWith('n') && !has.contains(p); });
                        if (has != needed)
                            problems << where + form.key() + " has other placeholders than the English";
                    }
                }
            }
        }
        QVERIFY2(problems.isEmpty(), qPrintable(problems.join('\n')));
    }

    void treeFollowsTheYearAndTheSun() {
        const QSize size(180, 320);
        const auto draw = [&](double month, double sun) { TreeScene::Moment at; at.month = month, at.sun = sun; return TreeScene::draw(size, at); };
        // The mean color of a part of the picture.
        const auto mean = [&](const QImage &image, double x, double y) {
            double sum[3] = {};
            for (int j = 0; j < 30; ++j)
                for (int i = 0; i < 30; ++i) {
                    const QColor c = image.pixelColor(int(x * size.width()) + i, int(y * size.height()) + j);
                    sum[0] += c.red() / 900.0, sum[1] += c.green() / 900.0, sum[2] += c.blue() / 900.0;
                }
            return QList<double>{sum[0], sum[1], sum[2]};
        };
        const auto covered = [&](const QImage &image, double from, double to) {
            int there = 0, all = 0;
            for (int y = 0; y < size.height(); ++y)
                for (int x = int(from * size.width()); x < int(to * size.width()); ++x, ++all)
                    there += image.pixelColor(x, y).alpha() > 0;
            return double(there) / all;
        };
        const QImage july = draw(6.5, 40), october = draw(9.5, 40), january = draw(0.5, 40), night = draw(6.5, -30);
        QCOMPARE(draw(6.5, 40), july);
        // Nothing at the left, all of it at the right, thinning out evenly between.
        QVERIFY(covered(july, 0, 0.05) < 0.02);
        QVERIFY(covered(july, 0.2, 0.4) < covered(july, 0.5, 0.7));
        QCOMPARE(covered(july, 0.85, 1), 1.0);
        // Green in summer, red in autumn, snow on the ground in January, dark at night.
        const auto crown = mean(july, 0.75, 0.38), turned = mean(october, 0.75, 0.38);
        QVERIFY(crown[1] > crown[0] && crown[1] > crown[2]);
        QVERIFY(turned[0] > turned[1] * 1.3);
        QVERIFY(mean(january, 0.8, 0.9)[2] > mean(july, 0.8, 0.9)[2] + 60);
        QVERIFY(mean(night, 0.75, 0.38)[1] < crown[1] / 2);
        // The land lets the page through, the tree doesn't.
        QVERIFY(july.pixelColor(size.width() - 3, 5).alpha() < 255);
        QCOMPARE(july.pixelColor(int(size.width() * 0.75), int(size.height() * 0.42)).alpha(), 255);
        // Every kind draws, is itself, and has a name on the page.
        QFile source(":/Tree.qml");
        QVERIFY(source.open(QIODevice::ReadOnly));
        const QString page = QString::fromUtf8(source.readAll());
        QList<QImage> seen;
        for (const QString &kind : TreeScene::kinds()) {
            TreeScene::Moment at;
            at.tree = kind, at.month = 9.6, at.lush = 0.5, at.snow = 0.1;
            const QImage image = TreeScene::draw(size, at);
            QVERIFY2(!seen.contains(image), qPrintable(kind));
            seen << image;
            QVERIFY2(page.contains(kind + ": qsTr("), qPrintable(kind));
        }
        // Weather: snow whitens, fog and heavy cloud take the color out of the land.
        const auto weather = [&](double snow, double cloud, double fog) { TreeScene::Moment at; at.month = 5.5, at.snow = snow, at.cloud = cloud, at.fog = fog; return TreeScene::draw(size, at); };
        const auto blueness = [&](const QImage &image) { const auto c = mean(image, 0.8, 0.02); return c[2] - c[0]; };
        QVERIFY(mean(weather(1, 0, 0), 0.8, 0.9)[2] > mean(weather(0, 0, 0), 0.8, 0.9)[2] + 60);
        QVERIFY(blueness(weather(0, 1, 0)) < blueness(weather(0, 0, 0)) / 2);
        QVERIFY(weather(0, 0.6, 0.8) != weather(0, 0.6, 0));
        // December runs on into January, and no size is too small to ask for.
        QVERIFY(qAbs(mean(draw(11.999, 40), 0.8, 0.9)[0] - mean(draw(0, 40), 0.8, 0.9)[0]) < 2);
        QVERIFY(TreeScene::draw({0, 0}, {}).isNull());
        QVERIFY(!TreeScene::draw({9, 9}, {}).isNull() && !TreeScene::draw({400, 12}, {}).isNull());
    }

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

    void gardenSuggestsWhatSuitsTheClimate() {
        QQmlEngine engine;
        QQmlComponent component(&engine);
        component.loadUrl(QUrl::fromLocalFile(QFINDTESTDATA("grows.qml")));
        QScopedPointer<QObject> object(component.create());
        QVERIFY2(object, qPrintable(component.errorString()));
        QFile source(":/Greenery.qml");
        QVERIFY(source.open(QIODevice::ReadOnly));
        const QString page = QString::fromUtf8(source.readAll());
        QVariant said;
        QMetaObject::invokeMethod(object.data(), "check", Q_RETURN_ARG(QVariant, said), Q_ARG(QVariant, page));
        QCOMPARE(said.toString(), QString());
        // Every kind of tree has wild plants to go with it.
        QFile grows(":/Grows.js");
        QVERIFY(grows.open(QIODevice::ReadOnly));
        const QString wild = QString::fromUtf8(grows.readAll()).section("var NATIVES", 1).section("\n}", 0, 0);
        for (const QString &tree : TreeScene::kinds())
            if (tree != "coastLiveOak" || !wild.contains(tree))
                QVERIFY2(wild.contains(tree + ": "), qPrintable(tree));
    }

    void treesAreNativeToTheTown() {
        QQmlEngine engine;
        QQmlComponent component(&engine);
        component.setData(R"(import QtQml
import 'qrc:/Biome.js' as Biome
QtObject { function check() {
    // Mean temperature and rain by month, rounded from the usual tables.
    const towns = [
        ["Baltimore", 39.3, -76.6, [1,3,7,13,18,24,26,25,21,15,9,4], [78,74,99,82,96,87,108,88,102,87,79,95], "mild", "whiteOak"],
        ["Burlington", 44.5, -73.2, [-7,-5,0,7,14,19,22,21,16,9,4,-3], [53,45,57,71,90,94,103,90,92,97,69,60], "continental", "sugarMaple"],
        ["Phoenix", 33.4, -112.1, [14,16,19,23,28,33,35,34,32,25,18,13], [22,22,21,6,3,1,23,24,15,14,14,19], "desertHot", "saguaro"],
        ["Seattle", 47.6, -122.3, [6,6,8,10,14,16,19,19,16,12,8,5], [147,95,106,81,49,37,15,25,41,99,160,145], "mediterranean", "douglasFir"],
        ["San Francisco", 37.7, -122.4, [11,12,13,14,14,16,16,17,17,16,14,11], [112,111,83,38,13,4,0,1,2,24,61,116], "mediterranean", "coastLiveOak"],
        ["Miami", 25.8, -80.2, [20,21,23,25,27,28,29,29,28,27,24,22], [46,54,62,86,160,267,187,226,250,193,90,62], "savanna", "cabbagePalm"],
        ["Fairbanks", 64.8, -147.7, [-22,-19,-12,1,9.7,16,17,14,7,-4,-16,-20], [15,11,6,8,15,35,55,48,28,21,17,16], "boreal", "whiteSpruce"],
        ["Denver", 39.7, -105, [0,1,5,9,14,20,24,23,18,11,4,0], [10,11,23,43,55,43,55,40,33,26,15,9], "steppeCold", "cottonwood"],
        ["London", 51.5, -0.1, [5,6,8,10,13,16,19,19,16,12,8,6], [59,45,39,42,46,47,46,53,50,65,67,57], "mild", "englishOak"],
        ["Rome", 41.9, 12.5, [8,8,11,13,18,22,25,25,21,17,12,9], [67,73,58,81,53,34,19,37,73,113,115,81], "mediterranean", "stonePine"],
        ["Nairobi", -1.3, 36.8, [20,20,21,20,19,18,17,18,19,20,19,19], [64,57,93,219,177,35,18,24,29,53,150,101], "", "umbrellaThorn"],
        ["Tokyo", 35.7, 139.7, [5,6,9,14,19,22,26,27,23,18,13,8], [60,57,116,134,140,168,156,155,225,235,96,58], "mild", "cherry"],
        ["Sydney", -33.9, 151.2, [23,23,22,19,16,14,13,14,17,19,20,22], [91,131,117,114,101,142,80,75,63,68,91,73], "mild", "gum"],
        ["Singapore", 1.35, 103.8, [27,27,28,28,28,28,28,28,28,28,27,27], [234,114,170,154,164,135,146,147,124,168,252,331], "rainforest", "coconutPalm"],
        ["Cairo", 30.1, 31.2, [14,15,18,22,26,28,29,29,27,24,19,15], [5,4,4,1,0,0,0,0,0,1,4,6], "desertHot", "datePalm"],
        ["Nuuk", 64.2, -51.7, [-8,-8,-8,-3,1,5,7,7,4,-1,-4,-6], [40,47,50,46,55,62,82,89,88,70,74,54], "tundra", "dwarfBirch"]]
    for (const [name, latitude, longitude, warmth, rain, kind, tree] of towns) {
        const at = { latitude, longitude }, found = Biome.climate(warmth, rain, latitude < 0)
        if (kind && found !== kind) return name + " is " + found
        if (Biome.tree(found, at, warmth) !== tree) return name + " has " + Biome.tree(found, at, warmth)
    }
    // A town not measured yet still gets one.
    if (Biome.climate([], [], false) !== "" || Biome.tree("", { latitude: 40, longitude: -75 }, null) !== "whiteOak") return "unmeasured"
    // Leaves are out by the last frost and turned by the first, on either side of the equator.
    const near = (a, b) => Math.abs(a - b) < 0.03
    const cold = { lastFrost: 140, firstFrost: 260 }, south = { lastFrost: 282, firstFrost: 120 }
    if (!near(Biome.season(140, cold, false), 3.5) || !near(Biome.season(260, cold, false), 9.75) || !near(Biome.season(282, south, true), 3.5)) return "frost"
    if (!near(Biome.season(0, {}, false), 0) || !near(Biome.season(0, {}, true), 6)) return "calendar"
    for (const c of [cold, south, {}]) for (let d = 0; d < 366; ++d) { const s = Biome.season(d, c, c === south); if (!(s >= 0 && s <= 12)) return "season " + d }
    // Every weather code there is looks like something, and rain is not snow.
    for (const code of [0,1,2,3,45,48,51,53,55,56,57,61,63,65,66,67,71,73,75,77,80,81,82,85,86,95,96,99]) {
        const s = Biome.sky(code)
        if (Object.values(s).some(v => !(v >= 0 && v <= 1)) || (s.snow > 0) !== [71,73,75,77,85,86].includes(code) || (s.rain > 0) !== (code > 48 && !(s.snow > 0))) return "code " + code
    }
    // What the forecast says of the snow comes first; a warm hour has none.
    if (Biome.lying({ snow: 0 }, 0, 1) !== 0 || Biome.lying({ snow: 0.2 }, 0, 0) !== 1 || Biome.lying({ temperature: 9 }, 0, 0.8) !== 0 || Biome.lying({ temperature: -4 }, 0, 0.8) !== 0.8 || !(Biome.lying({}, 1, 0) > 0.8)) return "snow"
    return ""
} })", {});
        QScopedPointer<QObject> object(component.create());
        QVERIFY2(object, qPrintable(component.errorString()));
        QVariant said;
        QMetaObject::invokeMethod(object.data(), "check", Q_RETURN_ARG(QVariant, said));
        QCOMPARE(said.toString(), QString());
    }

    void monthsOfTheYearAreAveraged() {
        QList<double> days;
        for (QDate d(2023, 1, 1); d.year() < 2025; d = d.addDays(1))
            days << (d.month() == 2 ? qQNaN() : d.month());
        QVERIFY(Weather::monthly(QDate(2023, 1, 1), days, 1).isEmpty());
        for (double &day : days)
            day = std::isnan(day) ? 2 : day;
        const QVariantList months = Weather::monthly(QDate(2023, 1, 1), days, 10);
        QCOMPARE(months.size(), 12);
        QCOMPARE(months[1].toDouble(), 20.0);
        QCOMPARE(months[11].toDouble(), 120.0);
        QVERIFY(Weather::monthly(QDate(), days, 1).isEmpty());
    }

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
        QVERIFY(makeDeck(desktop.paths().decks + "/second", R"({"schemaVersion":1,"name":"Second"})"));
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
        // The weather goes with the time that is given, not the time of writing.
        for (const auto &[time, there] : {std::pair("0:10", true), std::pair("", false), std::pair("0:20", true)}) {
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

QTEST_MAIN(AlmanacTests)
#include "almanac_tests.moc"
