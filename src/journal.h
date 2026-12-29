#pragma once

#include <QDate>
#include <QJsonObject>
#include <QObject>
#include <QVariantList>
#include <QVariantMap>

#include <optional>
#include <utility>

class QLockFile;
class Reminders;

// What the user saw and when, and the plants they look after. Both are in one file
// that is theirs, never sent anywhere. Every change reads it again first, so two
// windows don't undo each other, and one that can't be read is left alone.
class Journal : public QObject {
    Q_OBJECT
    // Newest first: { id, kind: animal | plant | sky | note, name, group, date (yyyy-MM-dd),
    // time (HH:mm or empty), place, note, temperature, code }. The clock is the computer's.
    Q_PROPERTY(QVariantList entries READ entries NOTIFY changed)
    // By name: { id, name, crop, need: 1 to 3, where: bed | pot | indoors, every (days, 0 goes
    // by the weather), watered: [yyyy-MM-dd, ...], wait (not before this day) }.
    Q_PROPERTY(QVariantList plants READ plants NOTIFY changed)
    // Empty, "broken" if the file can't be read, "save" if it can't be written, "timer".
    Q_PROPERTY(QString problem READ problem NOTIFY changed)
    Q_PROPERTY(QString file READ file CONSTANT)
    // A notification each day something wants water, also when Almanac is closed.
    Q_PROPERTY(bool reminding READ reminding NOTIFY changed)
    Q_PROPERTY(int hour READ hour NOTIFY changed)
    Q_PROPERTY(bool canRemind READ canRemind CONSTANT)

public:
    struct Paths {
        QString file;
        // Where systemd looks for the user's own units, what it is steered with, and
        // the program the unit starts.
        QString units;
        QString systemctl = "systemctl";
        QString program;
        // Used in place of systemd where that is out of reach.
        Reminders *keeper = nullptr;
    };
    static Paths userPaths();
    explicit Journal(const Paths &paths = userPaths(), QObject *parent = nullptr);

    QVariantList entries() const { return m_entries; }
    QVariantList plants() const { return m_plants; }
    QString problem() const { return m_problem; }
    QString file() const { return m_paths.file; }
    bool reminding() const;
    int hour() const;
    bool canRemind() const;

    // Adds one, or changes the one with its id. Empty if it went well, or what is
    // wrong: "name", "date", "time", "future", "full", "save" or "broken".
    Q_INVOKABLE QString write(const QVariantMap &entry);
    Q_INVOKABLE QString keep(const QVariantMap &plant);
    Q_INVOKABLE bool remove(const QString &id);
    Q_INVOKABLE void water(const QString &id);
    // Takes back today's.
    Q_INVOKABLE void unwater(const QString &id);
    // The soil is still damp: ask again in two days.
    Q_INVOKABLE void wait(const QString &id);
    Q_INVOKABLE void reload();
    Q_INVOKABLE void remind(bool on, int hour);

    // When a plant wants water next: { date, days (from today, below 0 is late), why: "", rain,
    // cool, heat or wait }, or no date while it rests in the cold. `weather` is
    // days with a date (ms, UTC), high and rain, as many as are known.
    Q_INVOKABLE QVariantMap due(const QVariantMap &plant, const QVariantList &weather) const { return due(plant, weather, QDate::currentDate()); }
    static QVariantMap due(const QVariantMap &plant, const QVariantList &weather, const QDate &today);
    // Days between waterings in mild, dry weather.
    Q_INVOKABLE static int usual(const QString &where, int need);
    // The words of today's notification, empty if nothing wants water.
    QString message(const QVariantList &weather, const QDate &today) const;
    // "6:30 pm" and the like as HH:mm; null if it is no time.
    Q_INVOKABLE static QString readTime(const QString &text);

signals:
    void changed();

private:
    bool load();
    bool begin(const QLockFile *lock);
    bool save();
    void run(const QString &commands, bool on);
    template <typename Change> void change(const QString &id, Change change);

    Paths m_paths;
    QVariantList m_entries, m_plants;
    // Whatever else a newer version keeps in there.
    QJsonObject m_rest;
    QString m_problem;
    // A change to the timer is under way, and what to do after it.
    bool m_setting = false;
    std::optional<std::pair<bool, int>> m_next;
};
