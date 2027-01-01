#pragma once

#include "app/requests.h"
#include "weather/providers.h"
#include "rainmap/radar.h"

#include <QDate>
#include <QList>
#include <QNetworkAccessManager>
#include <QObject>
#include <QPointer>
#include <QTimeZone>
#include <QVariantList>
#include <QVariantMap>

#include <functional>
#include <map>

class QNetworkReply;

// The forecast, and what twenty past years say about frost, for one town the
// user picks. Nothing is asked for until then. Forecasts and frost share rounded coordinates.
class Weather : public QObject {
    Q_OBJECT
    // name, latitude, longitude, country; empty until a town is picked.
    Q_PROPERTY(QString source READ source NOTIFY changed)
    Q_PROPERTY(QString notice MEMBER m_notice NOTIFY changed)
    Q_PROPERTY(bool temporaryKey MEMBER m_temporaryKey NOTIFY changed)
    Q_PROPERTY(bool sharing READ sharing WRITE setSharing NOTIFY changed)
    Q_PROPERTY(QVariantList sites MEMBER m_sites NOTIFY changed)
    Q_PROPERTY(Radar *radar READ radar CONSTANT)
    Q_PROPERTY(QVariantMap place READ place NOTIFY placeChanged)
    Q_PROPERTY(bool imperial READ imperial WRITE setImperial NOTIFY placeChanged)
    Q_PROPERTY(QVariantList found READ found NOTIFY foundChanged)
    Q_PROPERTY(bool searchFailed READ searchFailed NOTIFY foundChanged)
    Q_PROPERTY(bool nothingFound READ nothingFound NOTIFY foundChanged)
    // now: { temperature, code, offset (of the town's clock from UTC, seconds) };
    // days: today on, { date, code, high, low, rain, chance } and, where known, feelsHigh,
    // feelsLow, wind, windFrom, gusts, uv, humidity, sunrise, sunset; hours: from the start of
    // today, { time, temperature, code, chance, light, wind, windFrom, pressure, snow (its depth in metres) }
    // and, where known, feels, dew, humidity, cloud (percent), rain (that hour's millimetres) and gusts. Times are the town's own clock.
    Q_PROPERTY(QVariantMap now READ now NOTIFY changed)
    Q_PROPERTY(QVariantList days READ days NOTIFY changed)
    Q_PROPERTY(QVariantList hours READ hours NOTIFY changed)
    // Millimetres in the seven days before today.
    Q_PROPERTY(double rainBefore READ rainBefore NOTIFY changed)
    Q_PROPERTY(double updated READ updated NOTIFY changed)
    // Whether the town's own clock is known.
    Q_PROPERTY(bool zoned READ zoned NOTIFY changed)
    // The week before today, { date, high, rain }, if the source tells.
    Q_PROPERTY(QVariantList past READ past NOTIFY changed)
    // See climateFrom().
    Q_PROPERTY(QVariantMap climate READ climate NOTIFY changed)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString problem READ problem NOTIFY changed)

public:
    struct Paths {
        QString settings;
        QString cache;
        QString omarchyPlace;
        QString state;
        QString testRoot;
#ifdef Q_OS_WIN
        QString credentialPrefix = "Almanac/Weather/";
#else
        QString secretTool = "secret-tool";
#endif
        QString locationTool = "omarchy-weather-location";
        QString archiveUrl = "https://archive-api.open-meteo.com/v1/archive";
        QString searchUrl = "https://geocoding-api.open-meteo.com/v1/search";
    };
    static Paths userPaths();

    explicit Weather(const Paths &paths = userPaths(), QObject *parent = nullptr);

    QString source() const { return m_source; }
    bool sharing() const { return m_sharing; }
    Radar *radar() { return &m_radar; }
    void setSharing(bool on);
    Q_INVOKABLE void useSource(const QString &name, const QString &key = {});
    Q_INVOKABLE void shareTown();
    Q_INVOKABLE bool addSite(const QString &name, const QString &address);
    Q_INVOKABLE void removeSite(int index);
    QVariantMap place() const { return m_place; }
    bool imperial() const { return m_imperial; }
    void setImperial(bool imperial);
    QVariantList found() const { return m_found; }
    bool searchFailed() const { return m_searchFailed; }
    bool nothingFound() const { return m_nothingFound; }
    QVariantMap now() const { return m_now; }
    QVariantList days() const { return m_days; }
    QVariantList hours() const { return m_hours; }
    double rainBefore() const { return m_rainBefore; }
    double updated() const { return m_updated; }
    bool zoned() const;
    // The name of the town's time zone, or empty.
    QByteArray zone() const { return m_zone.isValid() ? m_zone.id() : QByteArray(); }
    QVariantList past() const { return m_past; }
    QVariantMap climate() const { return m_climate; }
    bool busy() const { return m_waiting > 0; }
    QString problem() const { return m_forecastProblem.isEmpty() ? m_archiveProblem : m_forecastProblem; }

    Q_INVOKABLE double townHour(double ms) const;
    Q_INVOKABLE double wall(double ms) const;
    Q_INVOKABLE double real(double wallMs) const;
    Q_INVOKABLE QString clock(double ms) const;
    Q_INVOKABLE QString dayName(double ms, const QString &format) const;
    Q_INVOKABLE void setForeground(bool active);
    Q_INVOKABLE void search(const QString &text);
    Q_INVOKABLE void choose(const QVariantMap &place);
    Q_INVOKABLE void forget();
    // The town set for Omarchy's own weather panel, if there is one.
    Q_INVOKABLE QVariantMap omarchyPlace() const;
    // Asks again if what is held is over an hour old.
    Q_INVOKABLE void refresh(bool evenIfFresh = false);

    // Frost dates and growing zone from daily lows, the first on `start`.
    // years; frostYears (how many had frost); lastFrost and firstFrost (days
    // from the start of the year, the middle one of all years, and only when at
    // least half had frost); lastFrostLate and firstFrostEarly (one year in ten
    // is later or earlier); coldest (the average year's lowest, Celsius); zone.
    // Also in there: warmth and rain, the mean Celsius and millimetres of each month.
    static QVariantList monthly(const QDate &start, const QList<double> &days, double times);
    static QVariantMap climateFrom(const QDate &start, const QList<double> &lows, bool south);
    static QString zoneOf(double celsius);

signals:
    void placeChanged();
    void foundChanged();
    void changed();
    void busyChanged();

private:
    void load();
    void save() const;
    void saveCache() const;
    void saveOptions() const;
    void publish();
    void accept(const Forecast &forecast);
    void requestSource(const QString &name, const QString &key, bool testing, bool asked);
    void national(const QJsonObject &point, bool testing);
#ifdef Q_OS_WIN
    void removeKey();
#endif
    void secret(const QString &key);
    bool reserve(const Provider &provider, bool keyed, bool asked);
    void notify(const QString &message);
    bool readArchive(const QByteArray &json);
    void askForecast(bool asked);
    void askClimate();
    void advance();
    void remember(const QVariantList &days, double today);
    void moveTo(const QString &name);
    void ask(Retry &retry, QString &problem, const QUrl &url, qint64 limit, const std::function<bool(const QByteArray &)> &read, bool last = true);
    void clearData();

    Paths m_paths;
    Retry m_forecastRetry, m_archiveRetry, m_searchRetry;
    // By source: the key last tried, and how long to leave it.
    struct Test { Retry retry; QString key; };
    std::map<QString, Test> m_tests;
    QNetworkAccessManager m_network;
    QPointer<QNetworkReply> m_search;
    QVariantMap m_place;
    bool m_imperial = false;
    QVariantList m_found;
    bool m_nothingFound = false;
    Radar m_radar;
    QString m_source = "Open-Meteo", m_key, m_notice;
    bool m_sharing = false, m_keyed = false, m_temporaryKey = false;
    QVariantList m_sites;
    QTimer m_timer;
    QVariantMap m_now;
    QVariantList m_days;
    QVariantList m_hours;
    double m_rainBefore = 0;
    double m_updated = 0;
    QVariantMap m_climate;
    QVariantList m_past;
    int m_waiting = 0;
    // Raised with the town, so answers for the last one are dropped.
    int m_round = 0;
    bool m_searchFailed = false;
    QString m_forecastProblem, m_archiveProblem, m_testProblem;
    QTimeZone m_zone;
    bool m_foreground = true;
};
