#pragma once

#include <QDate>
#include <QList>
#include <QNetworkAccessManager>
#include <QObject>
#include <QPointer>
#include <QTimer>
#include <QVariantList>
#include <QVariantMap>

#include <functional>

class QNetworkReply;

// The forecast, and what twenty past years say about frost, for one town the
// user picks. Nothing is asked for until then. Only the town's rounded
// coordinates are sent, to Open-Meteo, and what is typed in the town search.
class Weather : public QObject {
    Q_OBJECT
    // name, latitude, longitude, country; empty until a town is picked.
    Q_PROPERTY(QVariantMap place READ place NOTIFY placeChanged)
    Q_PROPERTY(bool imperial READ imperial WRITE setImperial NOTIFY placeChanged)
    Q_PROPERTY(QVariantList found READ found NOTIFY foundChanged)
    // Nothing matched the last finished search.
    Q_PROPERTY(bool nothingFound READ nothingFound NOTIFY foundChanged)
    // now: { temperature, code }; days: today on, { date, code, high, low, rain, chance }
    Q_PROPERTY(QVariantMap now READ now NOTIFY changed)
    Q_PROPERTY(QVariantList days READ days NOTIFY changed)
    // Millimetres in the seven days before today.
    Q_PROPERTY(double rainBefore READ rainBefore NOTIFY changed)
    Q_PROPERTY(double updated READ updated NOTIFY changed)
    // See climateFrom().
    Q_PROPERTY(QVariantMap climate READ climate NOTIFY changed)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString problem READ problem NOTIFY changed)

public:
    struct Paths {
        QString settings;
        QString cache;
        QString omarchyPlace;
        QString forecastUrl = "https://api.open-meteo.com/v1/forecast";
        QString archiveUrl = "https://archive-api.open-meteo.com/v1/archive";
        QString searchUrl = "https://geocoding-api.open-meteo.com/v1/search";
    };
    static Paths userPaths();

    explicit Weather(const Paths &paths = userPaths(), QObject *parent = nullptr);

    QVariantMap place() const { return m_place; }
    bool imperial() const { return m_imperial; }
    void setImperial(bool imperial);
    QVariantList found() const { return m_found; }
    bool nothingFound() const { return m_nothingFound; }
    QVariantMap now() const { return m_now; }
    QVariantList days() const { return m_days; }
    double rainBefore() const { return m_rainBefore; }
    double updated() const { return m_updated; }
    QVariantMap climate() const { return m_climate; }
    bool busy() const { return m_waiting > 0; }
    QString problem() const { return m_problem; }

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
    bool readForecast(const QByteArray &json);
    bool readArchive(const QByteArray &json);
    void askForecast();
    void askClimate();
    void ask(const QUrl &url, qint64 limit, const std::function<bool(const QByteArray &)> &read);
    void clearData();

    Paths m_paths;
    QNetworkAccessManager m_network;
    QPointer<QNetworkReply> m_search;
    QVariantMap m_place;
    bool m_imperial = false;
    QVariantList m_found;
    bool m_nothingFound = false;
    QVariantMap m_now;
    QVariantList m_days;
    double m_rainBefore = 0;
    double m_updated = 0;
    QVariantMap m_climate;
    int m_waiting = 0;
    // Raised with the town, so answers for the last one are dropped.
    int m_round = 0;
    QString m_problem;
};
