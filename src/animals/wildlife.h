#pragma once

#include "app/requests.h"

#include <QDate>
#include <QNetworkAccessManager>
#include <QObject>
#include <QVariantList>
#include <QVariantMap>

#include <functional>

class Weather;

// The birds and animals people see near the town at this time of year, counted
// by iNaturalist. Off until the user turns it on; then the town's position,
// rounded to about ten kilometres, is sent there once a month.
class Wildlife : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool on READ on WRITE setOn NOTIFY changed)
    // Most seen first: { id, name, latin, group, count, special }. special:
    // seen far more now than in the rest of the year.
    Q_PROPERTY(QVariantList birds READ birds NOTIFY changed)
    Q_PROPERTY(QVariantList others READ others NOTIFY changed)
    Q_PROPERTY(bool busy READ busy NOTIFY changed)
    Q_PROPERTY(QString problem READ problem NOTIFY changed)

public:
    struct Paths {
        QString settings;
        QString cache;
        QString service = "https://api.inaturalist.org/v1";
    };
    static Paths userPaths();

    explicit Wildlife(Weather *weather, const Paths &paths = userPaths(), QObject *parent = nullptr);

    bool on() const { return m_on; }
    void setOn(bool on);
    QVariantList birds() const { return m_birds; }
    QVariantList others() const { return m_others; }
    bool busy() const { return m_waiting > 0; }
    QString problem() const { return m_problem; }

    // Asks if what is held is for another month or town.
    Q_INVOKABLE void setViewing(bool viewing);
    Q_INVOKABLE void refresh();
    // A few words about one of them, answered by told().
    Q_INVOKABLE void describe(int id);

    // The species in one answer, marking those with twice their share of the
    // year's sightings (from the year's answer) in this month's.
    static QVariantList species(const QByteArray &month, const QByteArray &year, int limit);
    // Wikipedia's opening words without their markup.
    static QString plainWords(const QString &html);

signals:
    void changed();
    // article: the title of its Wikipedia article, or empty.
    void told(int id, const QString &text, const QString &article, const QVariantMap &photo);

private:
    void ask(const QString &path, const QList<QPair<QString, QString>> &query, const std::function<void(const QByteArray &)> &done);
    void askFor(const QString &classes, int limit, const std::function<void(const QVariantList &)> &done);
    void describeNext();
    QString key() const;
    void load();
    void store() const;

    Weather *m_weather;
    Paths m_paths;
    bool m_on = false;
    bool m_viewing = true;
    std::function<void()> m_resume;
    QVariantList m_birds;
    QVariantList m_others;
    // The month and place the lists are for.
    QString m_key;
    // The one being asked about, and the one picked meanwhile.
    int m_describing = 0, m_next = 0;
    int m_waiting = 0;
    int m_round = 0;
    QString m_problem;
    Retry m_retry;
    QNetworkAccessManager m_network;
};
