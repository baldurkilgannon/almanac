#pragma once

#include "app/requests.h"

#include <QElapsedTimer>
#include <QNetworkAccessManager>
#include <QHash>
#include <QTimer>
#include <QVariantMap>

#include <functional>

class QJsonObject;

// RainViewer's rain radar for whatever part of the world map is in view: the newest
// picture first, and the hour before it once somebody wants to see it move.
class Radar : public QObject {
    Q_OBJECT
    // { time, whole, tiles: [{ file, z, x, y }] }, oldest first.
    Q_PROPERTY(QVariantList frames READ frames NOTIFY changed)
    // Squares that show where no radar reaches, in the same form.
    Q_PROPERTY(QVariantList beyond READ beyond NOTIFY changed)
    Q_PROPERTY(bool enabled READ enabled WRITE setEnabled NOTIFY changed)
    Q_PROPERTY(bool failed READ failed NOTIFY changed)
    Q_PROPERTY(bool busy READ busy NOTIFY changed)
public:
    Radar();
    void setup(const QString &settings, const QString &cache, const QString &testRoot);
    bool viewing() const { return m_viewing; }
    bool enabled() const { return m_enabled; }
    bool failed() const { return m_failed; }
    bool busy() const { return !m_waiting.isEmpty() || !m_asking.isEmpty(); }
    QVariantList frames() const { return m_frames; }
    QVariantList beyond() const { return m_beyond; }
    void setEnabled(bool enabled);
    // A map is in view: its middle, its zoom and its size in pixels.
    Q_INVOKABLE void look(double latitude, double longitude, double zoom, double width, double height);
    // The hour before as well.
    Q_INVOKABLE void wantPast(bool past);
    // No map is in view any more.
    Q_INVOKABLE void leave();
    // The town is forgotten, and with it the squares round it.
    void forget();

    struct Square {
        int z, x, y;
        bool operator==(const Square &) const = default;
    };
    // Those to ask for, from the middle outwards: twelve at most.
    static QList<Square> squares(double latitude, double longitude, double zoom, double width, double height);
signals:
    void changed();
private:
    struct Want { QUrl url; QString file; };
    void update();
    void load(const QJsonObject &index);
    void plan();
    void show();
    void next();
    void stop();
    void get(const QUrl &url, const QString &file, const std::function<bool(QByteArray)> &done);
    QString fileOf(const QString &path, const Square &square) const;
    QNetworkAccessManager m_network;
    QTimer m_refresh, m_settle, m_step;
    QString m_dir, m_test, m_settings, m_host;
    QVariantList m_frames, m_beyond;
    bool m_enabled = false, m_viewing = false, m_failed = false, m_past = false;
    Retry m_retry;
    qint64 m_newest = 0;
    struct Frame { qint64 time; QString path; };
    QList<Frame> m_index;
    QList<Square> m_squares;
    QList<Want> m_waiting;
    // What is under way, and the file each is for; none for the list of pictures.
    QHash<QNetworkReply *, QString> m_asking;
    // When the last requests went out: RainViewer allows a hundred a minute.
    QElapsedTimer m_clock;
    QList<qint64> m_sent;
};
