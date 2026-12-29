#pragma once

#include "app/requests.h"

#include <QDate>
#include <QFileSystemWatcher>
#include <QNetworkAccessManager>
#include <QObject>
#include <QPointer>
#include <QTimer>
#include <QVariantList>
#include <QVariantMap>

class QNetworkReply;

// The people whose charts Almanac shows. The user's own details are the
// horoscope plugin's birth.json, so the bar and this window always agree; the
// others are kept in a file only the user can read. Nothing of either is ever
// sent anywhere. Looking up somebody famous sends the typed name to Wikidata.
class Charts : public QObject {
    Q_OBJECT
    // The user first, then the others by name: { id, you, name, date, time,
    // timeKnown, place, zone, latitude, longitude, ms, famous, complete }.
    // complete: there is enough to draw a chart from.
    Q_PROPERTY(QVariantList people READ people NOTIFY changed)
    // The horoscope plugin's words, by key: natal.Sun.aries and so on.
    Q_PROPERTY(QVariantMap words READ words NOTIFY changed)
    // Famous people by the searched name: { id, name, about }.
    Q_PROPERTY(QVariantList found READ found NOTIFY foundChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY foundChanged)
    // How the last search or lookup went: "", "nobody",
    // "nodate", "young", "disk" or "network".
    Q_PROPERTY(QString trouble READ trouble NOTIFY foundChanged)

public:
    struct Paths {
        QString birth;
        QString people;
        QString plugin;
        QString wikidata = "https://www.wikidata.org/w/api.php";
    };
    static Paths userPaths();

    explicit Charts(const Paths &paths = userPaths(), QObject *parent = nullptr);

    QVariantList people() const { return m_people; }
    QVariantMap words() const { return m_words; }
    QVariantList found() const { return m_found; }
    bool busy() const { return !m_reply.isNull(); }
    QString trouble() const { return m_trouble; }

    // The moment of a birth in milliseconds, noon when there is no time.
    // { ms } or { problem: "date", "time", "place" or "zone" }.
    Q_INVOKABLE QVariantMap moment(const QString &date, const QString &time, const QVariantMap &place, bool you) const;
    // person: id ("" for a new one, "you"), name, date, time, place { name,
    // latitude, longitude, zone }, and sunSign for the user's own. The id it was
    // saved under, or { problem }, which can also be "name" or "disk".
    Q_INVOKABLE QVariantMap save(const QVariantMap &person);
    Q_INVOKABLE bool remove(const QString &id);
    // The horoscope plugin's list of towns, for Places.js; empty without it.
    Q_INVOKABLE QString towns() const;

    Q_INVOKABLE void search(const QString &name);
    // Adds one of those found; added() says under which id.
    Q_INVOKABLE void add(const QString &id);
    Q_INVOKABLE void clearSearch();

    // The best known birth date in Wikidata's P569 claims, in today's calendar.
    static QDate birthDate(const QByteArray &json);

signals:
    void changed();
    void foundChanged();
    void added(const QString &id);

private:
    void reload();
    bool write(const QString &path, const QByteArray &json) const;
    bool writePeople(const QVariantList &others) const;
    QNetworkReply *ask(const QList<QPair<QString, QString>> &query);
    QJsonDocument answer(QNetworkReply *reply);
    void settle(const QString &trouble);

    Paths m_paths;
    QVariantList m_people;
    // The file of the others is there but can't be read.
    bool m_broken = false;
    QVariantMap m_words;
    QVariantList m_found;
    QString m_trouble;
    QFileSystemWatcher m_watcher;
    QTimer m_debounce;
    Retry m_retry;
    QNetworkAccessManager m_network;
    QPointer<QNetworkReply> m_reply;
};
