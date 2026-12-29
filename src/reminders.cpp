#include "reminders.h"

#include "jsonfile.h"

#include <QCoreApplication>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusVariant>
#include <QEventLoop>
#include <QFileSystemWatcher>
#include <QJsonArray>
#include <QProcess>
#include <QTimer>
#include <QUuid>

#include <fcntl.h>
#include <sys/file.h>
#include <unistd.h>

namespace {
const QString DESKTOP = "org.freedesktop.portal.Desktop", OBJECT = "/org/freedesktop/portal/desktop";

QDBusMessage call(const QString &interface, const QString &method, const QVariantList &arguments) {
    auto message = QDBusMessage::createMethodCall(DESKTOP, OBJECT, interface, method);
    message.setArguments(arguments);
    return message;
}

// Whether this desktop's portal has a part.
bool has(const QString &interface) {
    const auto answer = QDBusConnection::sessionBus().call(call("org.freedesktop.DBus.Properties", "Get", {interface, "version"}), QDBus::Block, 3000);
    return answer.type() == QDBusMessage::ReplyMessage;
}

QString today(const QDateTime &now) { return now.date().toString(Qt::ISODate); }
bool waits(const QJsonObject &all) { return !all["once"].toArray().isEmpty() || all["hour"].toInt(-1) >= 0; }
}

bool Reminders::needed() { return QFileInfo::exists("/.flatpak-info"); }

Reminders::Paths Reminders::userPaths() {
    return {qEnvironmentVariable("XDG_DATA_HOME", QDir::homePath() + "/.local/share") + "/almanac/reminders.json", QCoreApplication::applicationFilePath()};
}

Reminders::Reminders(const Paths &paths, QObject *parent) : QObject(parent), m_paths(paths) {}

bool Reminders::possible() const { return !m_paths.portal || has("org.freedesktop.portal.Notification"); }
bool Reminders::lasting() const { return m_paths.portal && has("org.freedesktop.portal.Background"); }

bool Reminders::change(const std::function<void(QJsonObject &)> &how) {
    const auto lock = hold(m_paths.file);
    QJsonObject all;
    if (!lock || !readSafely(m_paths.file, all))
        return false;
    how(all);
    return writeObject(m_paths.file, all);
}

// Asks the desktop to let Almanac run without a window. One that has no such rule has nothing against it.
void Reminders::allow(bool autostart, const Done &done) {
    if (!m_paths.portal)
        return done(true);
    m_asked << done;
    if (m_asked.size() > 1)
        return;
    auto bus = QDBusConnection::sessionBus();
    const QString token = "almanac" + QUuid::createUuid().toString(QUuid::Id128);
    const QString request = OBJECT + "/request/" + bus.baseService().mid(1).replace('.', '_') + "/" + token;
    bus.connect(DESKTOP, request, "org.freedesktop.portal.Request", "Response", this, SLOT(answered(uint, QVariantMap)));
    const QVariantMap options{{"handle_token", token}, {"reason", tr("To remind you when a reminder is due.")}, {"autostart", autostart},
                              {"commandline", QStringList{"almanac", "--wait"}}};
    auto *watcher = new QDBusPendingCallWatcher(bus.asyncCall(call("org.freedesktop.portal.Background", "RequestBackground", {"", options})), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher *watcher) {
        if (watcher->isError())
            answered(0, {{"background", true}});
        watcher->deleteLater();
    });
}

void Reminders::answered(uint response, const QVariantMap &results) {
    const bool ok = response == 0 && results["background"].toBool();
    for (const Done &done : std::exchange(m_asked, {}))
        done(ok);
}

void Reminders::add(double ms, const QString &message, const Done &done) {
    allow(true, [=, this](bool allowed) {
        const bool ok = allowed && change([&](QJsonObject &all) {
            auto once = all["once"].toArray();
            once << QJsonObject{{"id", QUuid::createUuid().toString(QUuid::Id128)}, {"at", ms}, {"text", message}};
            all["once"] = once;
        });
        if (ok)
            start();
        done(ok);
    });
}

void Reminders::setDaily(int hour, const Done &done) {
    const auto set = [=, this](bool allowed) {
        const bool ok = allowed && change([&](QJsonObject &all) {
            const auto now = QDateTime::currentDateTime();
            all["hour"] = hour;
            // An hour that has passed today begins tomorrow.
            all["said"] = hour <= now.time().hour() ? today(now) : QString();
        });
        if (ok && hour >= 0)
            start();
        done(ok);
    };
    hour < 0 ? set(true) : allow(true, set);
}

int Reminders::daily() const { return readObject(m_paths.file)["hour"].toInt(-1); }
bool Reminders::pending() const { return waits(readObject(m_paths.file)); }

void Reminders::start() const {
    if (!pending())
        return;
    QProcess process;
    process.setProgram(m_paths.program);
    process.setArguments({"--wait"});
    process.setStandardInputFile(QProcess::nullDevice());
    process.setStandardOutputFile(QProcess::nullDevice());
    process.setStandardErrorFile(QProcess::nullDevice());
    process.startDetached();
}

qint64 Reminders::tick(const QDateTime &now, const Say &say, const std::function<QString()> &watering) {
    const qint64 ms = now.toMSecsSinceEpoch();
    const auto all = readObject(m_paths.file);
    QStringList gone;
    for (const auto &value : all["once"].toArray()) {
        const auto one = value.toObject();
        const double late = ms - one["at"].toDouble();
        // One that can't be shown is tried again, for as long as it is any use.
        if (late > 3600000 || (late >= 0 && say(one["text"].toString())))
            gone << one["id"].toString();
    }
    const int hour = all["hour"].toInt(-1);
    bool said = false;
    if (hour >= 0 && now.time().hour() >= hour && all["said"].toString() != today(now)) {
        const QString words = watering();
        said = words.isEmpty() || say(words);
    }
    if (said || !gone.isEmpty())
        change([&](QJsonObject &fresh) {
            QJsonArray left;
            for (const auto &one : fresh["once"].toArray())
                if (!gone.contains(one.toObject()["id"].toString()))
                    left << one;
            fresh["once"] = left;
            if (said)
                fresh["said"] = today(now);
        });
    const auto left = readObject(m_paths.file);
    if (!waits(left))
        return -1;
    // The clock may be set or the computer sleep meanwhile, so never for long.
    double next = 60000;
    for (const auto &one : left["once"].toArray())
        if (const double in = one.toObject()["at"].toDouble() - ms; in > 0)
            next = qMin(next, in);
    return qint64(qMax(1000.0, next));
}

int Reminders::wait(const std::function<QString()> &watering) {
    QDir().mkpath(QFileInfo(m_paths.file).path());
    // Held by the system for as long as this runs, so a crash leaves nothing behind.
    const int only = ::open(QFile::encodeName(m_paths.file + ".waiting").constData(), O_RDWR | O_CREAT | O_CLOEXEC, 0600);
    if (only < 0 || ::flock(only, LOCK_EX | LOCK_NB) != 0) {
        if (only >= 0)
            ::close(only);
        return only < 0;
    }
    QEventLoop loop;
    QTimer timer;
    timer.setSingleShot(true);
    // A new one may be due before the next look.
    QFileSystemWatcher watcher({QFileInfo(m_paths.file).path()});
    const auto look = [&] {
        qint64 next = tick(QDateTime::currentDateTime(), m_paths.portal ? Say(notify) : Say([](const QString &) { return true; }), watering);
        if (next < 0) {
            // With the file held, so that one added just now finds nobody waiting and starts another.
            const auto lock = hold(m_paths.file);
            if (!pending()) {
                ::close(only);
                loop.quit();
                return;
            }
            next = 1000;
        }
        timer.start(next);
    };
    connect(&timer, &QTimer::timeout, &loop, look);
    connect(&watcher, &QFileSystemWatcher::directoryChanged, &loop, [&] { timer.start(300); });
    QTimer::singleShot(0, &loop, look);
    loop.exec();
    return 0;
}

bool Reminders::notify(const QString &message) {
    const QVariantMap what{{"title", "Almanac"}, {"body", message}};
    const auto answer = QDBusConnection::sessionBus().call(call("org.freedesktop.portal.Notification", "AddNotification", {QUuid::createUuid().toString(QUuid::Id128), what}), QDBus::Block, 10000);
    return answer.type() == QDBusMessage::ReplyMessage;
}
