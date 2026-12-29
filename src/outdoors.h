#pragma once

#include <QObject>
#include <functional>
#include <QVariantList>

// The user's own hunting and fishing seasons, kept in one file, and desktop
// reminders, which systemd keeps when Almanac is closed. On Omarchy they
// are named as its own are, so its list shows them and can cancel them.
class Reminders;

class Outdoors : public QObject {
    Q_OBJECT
    // Whether reminders are kept by Almanac itself, and then whether they go on after a restart unopened.
    Q_PROPERTY(bool boxed READ boxed CONSTANT)
    Q_PROPERTY(bool lasting READ lasting CONSTANT)
    // { name, from, to, fishing }: the first and last day, as yyyy-MM-dd, soonest to end first.
    Q_PROPERTY(QVariantList seasons READ seasons NOTIFY changed)
    // Shooting light ends half an hour after sunset, not at sunset.
    Q_PROPERTY(bool late READ late WRITE setLate NOTIFY changed)
    Q_PROPERTY(bool canRemind READ canRemind CONSTANT)

public:
    struct Paths {
        QString file;
        QString timer = "systemd-run";
        // Where Omarchy keeps the words of each reminder; empty elsewhere.
        QString reminders = {};
        // Used in place of systemd where that is out of reach.
        Reminders *keeper = nullptr;
    };
    static Paths userPaths();
    // The command that shows `message` at a moment.
    static QStringList reminder(const QString &unit, double ms, const QString &message, const QString &note);
    explicit Outdoors(const Paths &paths = userPaths(), QObject *parent = nullptr);

    QVariantList seasons() const { return m_seasons; }
    bool late() const { return m_late; }
    void setLate(bool late);
    bool canRemind() const;
    bool boxed() const { return m_paths.keeper; }
    bool lasting() const;
    // Empty if it went well, or "wrong", "full" or "save".
    Q_INVOKABLE QString add(const QString &name, const QString &from, const QString &to, bool fishing);
    Q_INVOKABLE void remove(int index);
    // Days from `today` (yyyy-MM-dd) to a date.
    Q_INVOKABLE int days(const QString &today, const QString &date) const;
    // Shows `message` as a desktop reminder at a moment; reminded() says whether it was set.
    Q_INVOKABLE void remind(double ms, const QString &message);

signals:
    void changed();
    void reminded(const QString &message, bool ok);

private:
    bool load();
    bool save() const;
    bool change(const std::function<void()> &how);
    Paths m_paths;
    QVariantList m_seasons;
    bool m_late = true;
};
