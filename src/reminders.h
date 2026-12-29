#pragma once

#include <QDateTime>
#include <QObject>
#include <QStringList>
#include <QVariantMap>

#include <functional>

class QJsonObject;

// Reminders for where Almanac is walled off from systemd, as in a Flatpak. They are
// kept in a file; a second Almanac without a window (`almanac --wait`) stays until
// each has been shown as a notification by the desktop's portal, and leaves when
// none is left. Desktops that allow it start it again at login; elsewhere it
// goes on when Almanac is next opened.
class Reminders : public QObject {
    Q_OBJECT

public:
    struct Paths {
        QString file;
        // What is started with --wait.
        QString program;
        // Asks and notifies through the desktop's portal; not in tests.
        bool portal = true;
    };
    using Done = std::function<void(bool)>;
    using Say = std::function<bool(const QString &)>;

    static bool needed();
    static Paths userPaths();
    explicit Reminders(const Paths &paths = userPaths(), QObject *parent = nullptr);

    // Whether the desktop shows notifications, and whether it can start Almanac at login.
    bool possible() const;
    bool lasting() const;

    void add(double ms, const QString &message, const Done &done);
    // Each day at `hour`, what wants water. -1 is off.
    void setDaily(int hour, const Done &done);
    int daily() const;
    bool pending() const;
    // Starts the one that waits, if anything is kept and none is running.
    void start() const;

    // Says what is due by now, forgets it, and returns how many milliseconds to
    // wait for the next, or -1 if nothing is left. One the computer slept through
    // is still said within the hour. `watering` gives the day's words, if any.
    qint64 tick(const QDateTime &now, const Say &say, const std::function<QString()> &watering);
    // The whole of `almanac --wait`.
    int wait(const std::function<QString()> &watering);
    static bool notify(const QString &message);

private slots:
    void answered(uint response, const QVariantMap &results);

private:
    bool change(const std::function<void(QJsonObject &)> &how);
    void allow(bool autostart, const Done &done);

    Paths m_paths;
    QList<Done> m_asked;
};
