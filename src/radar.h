#pragma once

#include "requests.h"

#include <QNetworkAccessManager>
#include <QPointer>
#include <QTimer>
#include <QVariantMap>

class Radar : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList frames READ frames NOTIFY changed)
    Q_PROPERTY(bool enabled READ enabled WRITE setEnabled NOTIFY changed)
    Q_PROPERTY(bool failed READ failed NOTIFY changed)
    Q_PROPERTY(double km READ km NOTIFY changed)
public:
    Radar();
    void setup(const QString &settings, const QString &cache, const QString &testRoot, const QVariantMap &place);
    void setPlace(const QVariantMap &place);
    bool enabled() const { return m_enabled; }
    bool failed() const { return m_failed; }
    double km() const { return m_km; }
    QVariantList frames() const { return m_frames; }
    void setEnabled(bool enabled);
    Q_INVOKABLE void view(bool visible);
signals:
    void changed();
private:
    void update();
    void load(const QJsonObject &index);
    void next();
    void get(const QUrl &url, const std::function<bool(QByteArray)> &done);
    QNetworkAccessManager m_network;
    QTimer m_refresh, m_step;
    QPointer<QNetworkReply> m_reply;
    QString m_dir, m_test, m_settings;
    QVariantMap m_place;
    QVariantList m_frames;
    bool m_enabled = false, m_viewing = false, m_failed = false;
    double m_km = 0;
    Retry m_retry;
    // The newest picture in the list being loaded, and in the last one shown whole.
    qint64 m_loading = 0, m_complete = 0;
    struct Tile { QUrl url; QString file; double x, y; };
    struct Frame { qint64 time; QList<Tile> tiles; };
    QList<Frame> m_pending;
};
