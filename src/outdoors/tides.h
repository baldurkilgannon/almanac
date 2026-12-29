#pragma once

#include "app/requests.h"

#include <QNetworkAccessManager>
#include <QObject>
#include <QVariantList>
#include <QVariantMap>

#include <functional>

class Weather;

// High and low water. In the US from NOAA's predictions for a tide station, by its
// number alone; elsewhere from Open-Meteo's sea levels at the town. Only once turned on.
class Tides : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool on READ on WRITE setOn NOTIFY changed)
    // { id, name, state, km } of the station in use; empty elsewhere and when none is near.
    Q_PROPERTY(QVariantMap station READ station NOTIFY changed)
    // The user picked it, so it stays when the town changes.
    Q_PROPERTY(bool picked READ picked NOTIFY changed)
    // { time, height (metres), high }, oldest first, from yesterday on.
    Q_PROPERTY(QVariantList tides READ tides NOTIFY changed)
    // NOAA or Open-Meteo; empty if there is nothing to ask.
    Q_PROPERTY(QString source READ source NOTIFY changed)
    Q_PROPERTY(bool busy READ busy NOTIFY changed)
    Q_PROPERTY(bool failed READ failed NOTIFY changed)
    // Asked, and the town isn't by the sea.
    Q_PROPERTY(bool inland READ inland NOTIFY changed)
    Q_PROPERTY(QVariantList found READ found NOTIFY foundChanged)

public:
    struct Paths {
        QString settings, cache;
        QString noaa = "https://api.tidesandcurrents.noaa.gov/api/prod/datagetter";
        QString marine = "https://marine-api.open-meteo.com/v1/marine";
    };
    static Paths userPaths();
    explicit Tides(Weather *weather, const Paths &paths = userPaths(), QObject *parent = nullptr);

    bool on() const { return m_on; }
    void setOn(bool on);
    QVariantMap station() const { return m_station; }
    bool picked() const { return !m_picked.isEmpty(); }
    QVariantList tides() const { return m_tides; }
    QString source() const { return m_key.section(':', 0, 0); }
    bool busy() const { return m_busy; }
    bool failed() const { return m_failed; }
    bool inland() const { return m_inland; }
    QVariantList found() const { return m_found; }
    // How many pages showing tides are in view; nothing is asked for otherwise.
    Q_INVOKABLE void view(bool visible);
    Q_INVOKABLE void search(const QString &text);
    // A station's number, or empty for the nearest.
    Q_INVOKABLE void pick(const QString &id);
    Q_INVOKABLE void refresh();

    static QVariantList predictions(const QByteArray &json);
    static QVariantList turns(const QByteArray &json, bool *sea = nullptr);

signals:
    void changed();
    void foundChanged();

private:
    void choose();
    void save() const;
    const QVariantList &stations();
    Weather *m_weather;
    Paths m_paths;
    QNetworkAccessManager m_network;
    Retry m_retry;
    QVariantList m_stations, m_tides, m_found;
    QVariantMap m_station;
    QString m_picked, m_key;
    bool m_on = false, m_busy = false, m_failed = false, m_inland = false;
    int m_viewing = 0;
    double m_asked = 0;
};
