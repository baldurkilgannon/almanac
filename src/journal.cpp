#include "journal.h"

#include "jsonfile.h"
#include "reminders.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QLocale>
#include <QProcess>
#include <QRegularExpression>
#include <QSaveFile>
#include <QStandardPaths>
#include <QTimeZone>
#include <QTimer>
#include <QUuid>

#include <algorithm>
#include <cmath>

namespace {
constexpr int MOST = 20000;
const QString UNIT = "almanac-watering";

QDate day(const QVariant &text) { return QDate::fromString(text.toString().trimmed(), "yyyy-MM-dd"); }
QString plain(const QVariant &text, int most) { return text.toString().simplified().left(most); }
QString newId() { return QUuid::createUuid().toString(QUuid::Id128).left(16); }

// Only what belongs in one, so an odd file can't upset the pages.
QVariantMap entryFrom(const QVariantMap &raw, QString *wrong) {
    static const QStringList kinds{"animal", "plant", "sky", "note"};
    const QString name = plain(raw["name"], 80), time = Journal::readTime(raw["time"].toString());
    const QDate date = day(raw["date"]);
    *wrong = name.isEmpty() ? "name" : !date.isValid() || date.year() < 1900 ? "date" : time.isNull() ? "time" : "";
    if (!wrong->isEmpty())
        return {};
    QVariantMap entry{{"id", plain(raw["id"], 40)}, {"kind", kinds.contains(raw["kind"].toString()) ? raw["kind"].toString() : "note"}, {"name", name},
                      {"group", plain(raw["group"], 30)}, {"date", date.toString(Qt::ISODate)}, {"time", time}, {"place", plain(raw["place"], 120)},
                      {"note", raw["note"].toString().trimmed().left(4000)}};
    for (const char *key : {"temperature", "code"})
        if (bool ok = false; raw.contains(key) && std::isfinite(raw[key].toDouble(&ok)) && ok)
            entry[key] = raw[key].toDouble();
    return entry;
}

QVariantMap plantFrom(const QVariantMap &raw, QString *wrong) {
    const QString name = plain(raw["name"], 80), where = raw["where"].toString();
    *wrong = name.isEmpty() ? "name" : "";
    if (!wrong->isEmpty())
        return {};
    QStringList watered;
    for (const QVariant &date : raw["watered"].toList())
        if (day(date).isValid())
            watered << day(date).toString(Qt::ISODate);
    watered.sort();
    watered.removeDuplicates();
    return {{"id", plain(raw["id"], 40)}, {"name", name}, {"crop", plain(raw["crop"], 30)}, {"need", qBound(1, raw["need"].toInt(), 3)},
            {"where", where == "pot" || where == "indoors" ? where : "bed"}, {"every", qBound(0, raw["every"].toInt(), 90)},
            {"watered", watered.mid(qMax(0, int(watered.size()) - 60))}, {"wait", day(raw["wait"]).toString(Qt::ISODate)}};
}

// How fast a day this warm dries the soil, beside a mild one.
double thirst(double high) { return high < 4 ? 0 : high < 12 ? 0.4 : high < 20 ? 0.8 : high < 27 ? 1 : high < 32 ? 1.4 : 1.8; }
}

Journal::Paths Journal::userPaths() {
    return {qEnvironmentVariable("XDG_DATA_HOME", QDir::homePath() + "/.local/share") + "/almanac/journal.json",
            qEnvironmentVariable("XDG_CONFIG_HOME", QDir::homePath() + "/.config") + "/systemd/user", "systemctl", QCoreApplication::applicationFilePath()};
}

Journal::Journal(const Paths &paths, QObject *parent) : QObject(parent), m_paths(paths) { load(); }

bool Journal::load() {
    QFile file(m_paths.file);
    if (!file.exists()) {
        m_entries.clear(), m_plants.clear(), m_rest = {};
        m_problem.clear();
        return true;
    }
    QJsonParseError error;
    const auto document = file.open(QIODevice::ReadOnly) ? QJsonDocument::fromJson(file.readAll(), &error) : QJsonDocument();
    if (!document.isObject()) {
        m_problem = "broken";
        return false;
    }
    m_rest = document.object();
    m_entries.clear(), m_plants.clear();
    QString wrong;
    for (const auto &value : m_rest["entries"].toArray())
        if (const auto entry = entryFrom(value.toObject().toVariantMap(), &wrong); wrong.isEmpty() && !entry["id"].toString().isEmpty())
            m_entries << entry;
    for (const auto &value : m_rest["plants"].toArray())
        if (const auto plant = plantFrom(value.toObject().toVariantMap(), &wrong); wrong.isEmpty() && !plant["id"].toString().isEmpty())
            m_plants << plant;
    m_problem.clear();
    return true;
}

// What is on disk now, before changing it.
bool Journal::begin(const QLockFile *lock) {
    const bool ok = load() && lock;
    if (!ok) {
        if (m_problem.isEmpty())
            m_problem = "save";
        emit changed();
    }
    return ok;
}

bool Journal::save() {
    std::stable_sort(m_entries.begin(), m_entries.end(), [](const QVariant &a, const QVariant &b) {
        const auto when = [](const QVariant &e) { return e.toMap()["date"].toString() + e.toMap()["time"].toString(); };
        return when(a) > when(b);
    });
    std::stable_sort(m_plants.begin(), m_plants.end(), [](const QVariant &a, const QVariant &b) {
        return QString::localeAwareCompare(a.toMap()["name"].toString(), b.toMap()["name"].toString()) < 0;
    });
    m_rest["entries"] = QJsonArray::fromVariantList(m_entries);
    m_rest["plants"] = QJsonArray::fromVariantList(m_plants);
    const auto data = QJsonDocument(m_rest).toJson();
    QSaveFile file(m_paths.file);
    const bool ok = QDir().mkpath(QFileInfo(m_paths.file).path()) && file.open(QIODevice::WriteOnly) && file.setPermissions(QFile::ReadOwner | QFile::WriteOwner)
        && file.write(data) == data.size() && file.commit();
    // What isn't on disk isn't shown as if it were.
    if (!ok)
        load();
    m_problem = ok ? "" : "save";
    emit changed();
    return ok;
}

void Journal::reload() {
    load();
    emit changed();
}

QString Journal::write(const QVariantMap &raw) {
    QString wrong;
    QVariantMap entry = entryFrom(raw, &wrong);
    if (!wrong.isEmpty())
        return wrong;
    const QString now = QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm");
    if (entry["date"].toString() > now.left(10) || (entry["date"].toString() == now.left(10) && entry["time"].toString() > now.mid(11)))
        return "future";
    const auto lock = hold(m_paths.file);
    if (!begin(lock.get()))
        return m_problem;
    const auto old = std::find_if(m_entries.begin(), m_entries.end(), [&](const QVariant &e) { return e.toMap()["id"] == entry["id"]; });
    if (!entry["id"].toString().isEmpty() && old != m_entries.end()) {
        *old = entry;
    } else {
        if (m_entries.size() >= MOST)
            return "full";
        entry["id"] = newId();
        m_entries.prepend(entry);
    }
    return save() ? "" : "save";
}

QString Journal::keep(const QVariantMap &raw) {
    QString wrong;
    QVariantMap plant = plantFrom(raw, &wrong);
    if (!wrong.isEmpty())
        return wrong;
    const auto lock = hold(m_paths.file);
    if (!begin(lock.get()))
        return m_problem;
    for (QVariant &old : m_plants)
        if (const auto was = old.toMap(); !plant["id"].toString().isEmpty() && was["id"] == plant["id"]) {
            // Its waterings are only changed by watering.
            plant["watered"] = was["watered"], plant["wait"] = was["wait"];
            old = plant;
            return save() ? "" : "save";
        }
    if (m_plants.size() >= 500)
        return "full";
    plant["id"] = newId();
    m_plants << plant;
    return save() ? "" : "save";
}

bool Journal::remove(const QString &id) {
    const auto lock = hold(m_paths.file);
    if (!begin(lock.get()))
        return false;
    const auto is = [&](const QVariant &one) { return one.toMap()["id"] == id; };
    m_entries.removeIf(is);
    m_plants.removeIf(is);
    return save();
}

template <typename Change> void Journal::change(const QString &id, Change change) {
    const auto lock = hold(m_paths.file);
    if (!begin(lock.get()))
        return;
    for (QVariant &one : m_plants)
        if (QVariantMap plant = one.toMap(); plant["id"] == id) {
            change(plant);
            one = plant;
            save();
            return;
        }
    emit changed();
}

void Journal::water(const QString &id) {
    change(id, [](QVariantMap &plant) {
        QStringList dates = plant["watered"].toStringList();
        if (const QString today = QDate::currentDate().toString(Qt::ISODate); !dates.contains(today))
            dates << today;
        plant["watered"] = dates.mid(qMax(0, int(dates.size()) - 60));
        plant["wait"] = "";
    });
}

void Journal::unwater(const QString &id) {
    change(id, [](QVariantMap &plant) {
        QStringList dates = plant["watered"].toStringList();
        dates.removeAll(QDate::currentDate().toString(Qt::ISODate));
        plant["watered"] = dates;
    });
}

void Journal::wait(const QString &id) {
    change(id, [](QVariantMap &plant) { plant["wait"] = QDate::currentDate().addDays(2).toString(Qt::ISODate); });
}

int Journal::usual(const QString &where, int need) {
    static const int days[3][3] = {{10, 6, 4}, {7, 3, 2}, {18, 9, 5}};
    return days[where == "pot" ? 1 : where == "indoors" ? 2 : 0][qBound(1, need, 3) - 1];
}

// The soil dries a share of the way each day, faster in heat, and rain fills it up
// again. When it has dried all the way the plant wants water. A rule of thumb: a
// finger in the soil knows better.
QVariantMap Journal::due(const QVariantMap &plant, const QVariantList &weather, const QDate &today) {
    const QStringList watered = plant["watered"].toStringList();
    const QString where = plant["where"].toString();
    const QDate wait = day(plant["wait"]);
    QHash<QDate, QVariantMap> known;
    double sum = 0;
    int count = 0;
    for (const QVariant &value : where == "indoors" ? QVariantList() : weather) {
        const QVariantMap one = value.toMap();
        known.insert(QDateTime::fromMSecsSinceEpoch(qint64(one["date"].toDouble()), QTimeZone::UTC).date(), one);
        if (one.contains("high"))
            sum += thirst(one["high"].toDouble()), ++count;
    }
    // Days without a figure, long past or not forecast yet, are taken to be like the known ones.
    const double other = count ? sum / count : 1;
    const auto dries = [&](QDate date) { const auto here = known.constFind(date); return here != known.cend() && here->contains("high") ? thirst((*here)["high"].toDouble()) : other; };
    const auto on = [&](QDate date, QString why) -> QVariantMap {
        if (wait.isValid() && date < wait)
            date = wait, why = "wait";
        // Nothing outside is watered in the frost, however dry: it waits for a milder day.
        if (QDate mild = std::max(date, today); dries(mild) <= 0) {
            while (dries(mild) <= 0 && today.daysTo(mild) < 120)
                mild = mild.addDays(1);
            if (dries(mild) <= 0)
                return {{"days", 999}, {"why", "cool"}};
            date = mild, why = "cool";
        }
        return {{"date", date.toString(Qt::ISODate)}, {"days", int(today.daysTo(date))}, {"why", why}};
    };
    if (watered.isEmpty() || !day(watered.last()).isValid())
        return on(today, "");
    // A clock that was wrong may have left a day ahead.
    const QDate last = std::min(day(watered.last()), today);
    if (const int every = plant["every"].toInt(); every > 0)
        return on(last.addDays(every), "");
    const int usual = Journal::usual(where, plant["need"].toInt());
    if (where == "indoors")
        return on(last.addDays(usual), "");

    double dry = 0, rained = 0;
    bool frozen = false;
    QDate since;
    for (QDate date = last.addDays(1); date <= today.addDays(120); date = date.addDays(1)) {
        dry += dries(date) / usual;
        // Under 2 mm hardly wets the soil. Leaves keep some off a pot.
        if (const double rain = known.value(date)["rain"].toDouble(); rain >= 2)
            dry = std::max(0.0, std::min(dry, 1.2) - rain / (where == "pot" ? 25.0 : 18.0)), rained += rain;
        // Dry a while ago, but rained on since: that did the watering.
        if (dry < 1 - 1e-9) {
            since = {};
            continue;
        }
        if (!since.isValid())
            since = date;
        // In the frost it waits, and rain that comes meanwhile still counts.
        if (date >= today && dries(date) > 0) {
            if (frozen)
                return on(date, rained > 0 ? "rain" : "cool");
            const int off = int(last.daysTo(since)) - usual;
            return on(since, off > 0 ? (rained > 0 ? "rain" : "cool") : off < 0 ? "heat" : "");
        }
        frozen = date >= today;
    }
    return {{"days", 999}, {"why", "cool"}};
}

QString Journal::message(const QVariantList &weather, const QDate &today) const {
    QStringList names;
    for (const QVariant &plant : m_plants)
        if (due(plant.toMap(), weather, today)["days"].toInt() <= 0)
            names << plant.toMap()["name"].toString();
    if (names.isEmpty())
        return {};
    const int more = int(names.size()) - 8;
    return tr("Water today: %1").arg(names.mid(0, 8).join(", ") + (more > 0 ? " …" : ""));
}

QString Journal::readTime(const QString &text) {
    const QString said = text.simplified().toUpper().remove('.');
    if (said.isEmpty())
        return "";
    for (const char *format : {"H:mm", "HH:mm", "h:mm AP", "h:mmAP", "h AP", "hAP"})
        if (const QTime time = QLocale::c().toTime(said, format); time.isValid())
            return time.toString("HH:mm");
    return {};
}

bool Journal::reminding() const { return m_paths.keeper ? m_paths.keeper->daily() >= 0 : QFile::exists(m_paths.units + "/" + UNIT + ".timer"); }

int Journal::hour() const {
    if (m_paths.keeper)
        return m_paths.keeper->daily() >= 0 ? m_paths.keeper->daily() : 8;
    QFile file(m_paths.units + "/" + UNIT + ".timer");
    if (!file.open(QIODevice::ReadOnly))
        return 8;
    const auto found = QRegularExpression("OnCalendar=\\S+ (\\d\\d):").match(QString::fromUtf8(file.readAll()));
    return found.hasMatch() ? found.captured(1).toInt() : 8;
}

bool Journal::canRemind() const {
    if (m_paths.keeper)
        return m_paths.keeper->possible();
    return !QStandardPaths::findExecutable(m_paths.systemctl).isEmpty() && !QStandardPaths::findExecutable("notify-send").isEmpty();
}

// systemd keeps this one over restarts, and runs a check it missed when the computer is on again.
void Journal::remind(bool on, int hour) {
    if (m_paths.keeper) {
        m_paths.keeper->setDaily(on ? qBound(0, hour, 23) : -1, [this](bool ok) {
            m_problem = ok ? "" : "timer";
            emit changed();
        });
        return;
    }
    // One change at a time, and of those that come meanwhile only the last.
    if (m_setting) {
        m_next = std::pair(on, hour);
        return;
    }
    const QString path = m_paths.units + "/" + UNIT;
    if (!on) {
        if (reminding())
            run("disable --now " + UNIT + ".timer", false);
        return;
    }
    QString program = m_paths.program;
    program.replace('\\', "\\\\").replace('"', "\\\"").replace('%', "%%").replace('$', "$$");
    const auto put = [](const QString &name, const QString &text) {
        QSaveFile file(name);
        return file.open(QIODevice::WriteOnly) && file.write(text.toUtf8()) >= 0 && file.commit();
    };
    const bool ok = QDir().mkpath(m_paths.units)
        && put(path + ".service", "[Unit]\nDescription=Almanac: plants to water today\n\n[Service]\nType=oneshot\nExecStart=\"" + program + "\" --water\n")
        && put(path + ".timer", QString("[Unit]\nDescription=Almanac: plants to water today\n\n[Timer]\nOnCalendar=*-*-* %1:00:00\nPersistent=true\n\n[Install]\nWantedBy=timers.target\n")
                                    .arg(qBound(0, hour, 23), 2, 10, QChar('0')));
    if (!ok) {
        m_problem = "timer";
        emit changed();
        return;
    }
    // Started anew, so another hour takes effect.
    run("enable " + UNIT + ".timer", true);
}

void Journal::run(const QString &commands, bool on) {
    m_setting = true;
    auto *process = new QProcess(this);
    process->setStandardOutputFile(QProcess::nullDevice());
    process->setStandardErrorFile(QProcess::nullDevice());
    const QString path = m_paths.units + "/" + UNIT;
    const auto done = [this, process, on, path](bool ok) {
        // Off is off, even where systemd had never heard of it.
        if (!on || !ok) {
            QFile::remove(path + ".timer");
            QFile::remove(path + ".service");
        }
        m_problem = ok || !on ? "" : "timer";
        process->deleteLater();
        m_setting = false;
        if (const auto next = std::exchange(m_next, std::nullopt))
            remind(next->first, next->second);
        emit changed();
    };
    connect(process, &QProcess::finished, this, [done](int code, QProcess::ExitStatus status) { done(!code && status == QProcess::NormalExit); });
    connect(process, &QProcess::errorOccurred, this, [done](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart)
            done(false);
    });
    QTimer::singleShot(10000, process, &QProcess::kill);
    const QString first = "\"$1\" --user daemon-reload", then = "\"$1\" --user " + commands, last = " && \"$1\" --user restart " + UNIT + ".timer";
    process->start("sh", {"-c", first + " && " + then + (on ? last : ""), "sh", m_paths.systemctl});
}
