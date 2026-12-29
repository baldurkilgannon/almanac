#include "outdoors.h"

#include "desktop.h"
#include "jsonfile.h"
#include "reminders.h"

#include <QDate>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonObject>
#include <QProcess>
#include <QStandardPaths>
#include <QTimeZone>
#include <QTimer>
#include <QtMath>

#include <algorithm>

namespace {
QDate date(const QVariant &text) { return QDate::fromString(text.toString().trimmed(), "yyyy-MM-dd"); }

QVariantMap season(const QString &name, const QString &from, const QString &to, bool fishing) {
    const QString plain = name.simplified().left(60);
    const QDate first = date(from), last = date(to);
    if (plain.isEmpty() || !first.isValid() || !last.isValid() || last < first || first.daysTo(last) > 366)
        return {};
    return {{"name", plain}, {"from", first.toString(Qt::ISODate)}, {"to", last.toString(Qt::ISODate)}, {"fishing", fishing}};
}

void sort(QVariantList &list) {
    std::stable_sort(list.begin(), list.end(), [](const QVariant &a, const QVariant &b) { return date(a.toMap()["to"]) < date(b.toMap()["to"]); });
}
}

Outdoors::Paths Outdoors::userPaths() {
    return {qEnvironmentVariable("XDG_CONFIG_HOME", QDir::homePath() + "/.config") + "/almanac/seasons.json", "systemd-run",
            onOmarchy() ? qEnvironmentVariable("XDG_RUNTIME_DIR", QDir::tempPath()) + "/omarchy-reminders" : QString()};
}

Outdoors::Outdoors(const Paths &paths, QObject *parent) : QObject(parent), m_paths(paths) { load(); }

bool Outdoors::load() {
    QJsonObject saved;
    if (!readSafely(m_paths.file, saved))
        return false;
    m_seasons.clear();
    m_late = saved["late"].toBool(true);
    for (const auto &value : saved["seasons"].toArray()) {
        const auto row = value.toObject();
        if (const auto valid = season(row["name"].toString(), row["from"].toString(), row["to"].toString(), row["fishing"].toBool()); !valid.isEmpty() && m_seasons.size() < 60)
            m_seasons << valid;
    }
    sort(m_seasons);
    return true;
}

// Changes what is on disk now, as another window may have saved since. False, with
// nothing changed, if that can't be read or written.
bool Outdoors::change(const std::function<void()> &how) {
    const auto lock = hold(m_paths.file);
    const auto seasons = m_seasons;
    const bool late = m_late;
    bool ok = lock && load();
    if (ok) {
        how();
        sort(m_seasons);
        ok = save();
    }
    if (!ok)
        m_seasons = seasons, m_late = late;
    emit changed();
    return ok;
}

bool Outdoors::save() const {
    return writeObject(m_paths.file, {{"late", m_late}, {"seasons", QJsonArray::fromVariantList(m_seasons)}});
}

void Outdoors::setLate(bool late) {
    if (late == m_late)
        return;
    change([&] { m_late = late; });
}

QString Outdoors::add(const QString &name, const QString &from, const QString &to, bool fishing) {
    const auto valid = season(name, from, to, fishing);
    if (valid.isEmpty())
        return "wrong";
    bool full = false;
    const bool ok = change([&] {
        full = m_seasons.size() >= 60;
        if (!full)
            m_seasons << valid;
    });
    return full ? "full" : ok ? "" : "save";
}

void Outdoors::remove(int index) {
    if (index < 0 || index >= m_seasons.size())
        return;
    const QVariant gone = m_seasons[index];
    change([&] { m_seasons.removeOne(gone); });
}

int Outdoors::days(const QString &today, const QString &day) const { return int(date(today).daysTo(date(day))); }

bool Outdoors::lasting() const { return m_paths.keeper && m_paths.keeper->lasting(); }

bool Outdoors::canRemind() const {
    if (m_paths.keeper)
        return m_paths.keeper->possible();
    return !QStandardPaths::findExecutable(m_paths.timer).isEmpty() && !QStandardPaths::findExecutable("notify-send").isEmpty();
}

// By the clock on the wall, not a count of minutes, which would stop while the computer sleeps.
QStringList Outdoors::reminder(const QString &unit, double ms, const QString &message, const QString &note) {
    const auto when = QDateTime::fromMSecsSinceEpoch(qint64(ms), QTimeZone::UTC).toString("yyyy-MM-dd HH:mm:ss") + " UTC";
    return {"--user", "--quiet", "--collect", "--expand-environment=no", "--on-calendar=" + when, "--timer-property=AccuracySec=5s", "--unit=" + unit,
            "sh", "-c", "notify-send -a Almanac -- Almanac \"$1\"; rm -f -- \"$2\"", "sh", message, note};
}

void Outdoors::remind(double ms, const QString &message) {
    const double now = QDateTime::currentMSecsSinceEpoch();
    if (!(ms > now + 1000) || ms > now + 4 * 86400000.0) {
        emit reminded(message, false);
        return;
    }
    if (m_paths.keeper) {
        m_paths.keeper->add(ms, message.simplified().left(200), [this, message](bool ok) { emit reminded(message, ok); });
        return;
    }
    const QString unit = QString(m_paths.reminders.isEmpty() ? "almanac-reminder-%1m-%2" : "omarchy-reminder-%1m-%2").arg(qCeil((ms - now) / 60000)).arg(qint64(now)), text = message.simplified().left(200);
    const QString note = m_paths.reminders.isEmpty() ? QString() : m_paths.reminders + "/" + unit + ".message";
    if (!note.isEmpty())
        QDir().mkpath(m_paths.reminders);
    if (QFile file(note); !note.isEmpty() && file.open(QIODevice::WriteOnly))
        file.write(text.toUtf8());
    auto *process = new QProcess(this);
    process->setStandardOutputFile(QProcess::nullDevice());
    process->setStandardErrorFile(QProcess::nullDevice());
    const auto done = [this, process, message, note](bool ok) {
        if (!ok && !note.isEmpty())
            QFile::remove(note);
        emit reminded(message, ok);
        process->deleteLater();
    };
    connect(process, &QProcess::finished, this, [done](int code, QProcess::ExitStatus status) { done(!code && status == QProcess::NormalExit); });
    connect(process, &QProcess::errorOccurred, this, [done](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart)
            done(false);
    });
    QTimer::singleShot(10000, process, &QProcess::kill);
    process->start(m_paths.timer, reminder(unit, ms, text, note));
}
