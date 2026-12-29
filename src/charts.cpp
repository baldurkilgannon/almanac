#include "charts.h"

#include "jsonfile.h"

#include "desktop.h"

#include <QCalendar>
#include <QCollator>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>
#include <QRegularExpression>
#include <QSaveFile>
#include <QTimeZone>
#include <QUrlQuery>
#include <QUuid>

#include <algorithm>

namespace {

QByteArray readFile(const QString &path, qint64 limit) {
    QFile file(path);
    return file.size() <= limit && file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

QString tidy(const QJsonValue &value, int limit) { return value.toString().simplified().left(limit); }

QDate readDate(const QString &text, int from) {
    static const QRegularExpression shape("^(\\d{4})-(\\d{1,2})-(\\d{1,2})$");
    const auto match = shape.match(text.trimmed());
    const QDate date(match.captured(1).toInt(), match.captured(2).toInt(), match.captured(3).toInt());
    return match.hasMatch() && date.isValid() && date.year() >= from && date <= QDate::currentDate() ? date : QDate();
}

QTime readTime(const QString &text) {
    static const QRegularExpression shape("^(\\d{1,2}):(\\d{2})$");
    const auto match = shape.match(text.trimmed());
    return match.hasMatch() ? QTime(match.captured(1).toInt(), match.captured(2).toInt()) : QTime();
}

// A place that charts can use has numbers for coordinates and a known zone.
bool wholePlace(const QJsonObject &person) {
    return person.value("latitude").isDouble() && person.value("longitude").isDouble()
        && qAbs(person.value("latitude").toDouble()) <= 90 && qAbs(person.value("longitude").toDouble()) <= 180
        && QTimeZone(person.value("zone").toString().toUtf8()).isValid();
}

// What QML gets of a saved person, or empty if it isn't one.
QVariantMap readPerson(const QJsonObject &raw, bool you) {
    const QDate date = readDate(raw.value("date").toString(), you ? 1900 : 1600);
    if (!date.isValid())
        return {};
    const QTime time = readTime(raw.value("time").toString());
    const bool timeKnown = raw.value("timeKnown").toBool() && time.isValid(), placed = wholePlace(raw);
    return {{"id", you ? "you" : tidy(raw.value("id"), 60)}, {"you", you}, {"name", tidy(raw.value("name"), 60)},
            {"date", date.toString(Qt::ISODate)}, {"time", timeKnown ? time.toString("HH:mm") : QString()},
            {"timeKnown", timeKnown}, {"place", tidy(raw.value("place"), 200)},
            {"zone", placed ? raw.value("zone").toString() : QString()},
            {"latitude", placed ? raw.value("latitude").toDouble() : 0.0}, {"longitude", placed ? raw.value("longitude").toDouble() : 0.0},
            {"ms", raw.value("ms").toDouble()}, {"famous", raw.value("famous").toBool()},
            // Somebody famous has only a date; anybody else needs their place.
            {"complete", raw.value("ms").isDouble() && (placed || (raw.value("famous").toBool() && !timeKnown))}};
}

} // namespace

Charts::Paths Charts::userPaths() {
    Paths paths;
    paths.people = Places::data() + "/people.json";
    paths.birth = QFileInfo(paths.people).path() + "/birth.json";
    paths.plugin = bundled() + "/horoscope";
#ifndef Q_OS_WIN
    if (onOmarchy()) {
        paths.birth = Places::state("baldur.horoscope") + "/birth.json";
        const QString plugin = Places::omarchyConfig() + "/plugins/baldur.horoscope";
        if (QFileInfo::exists(plugin))
            paths.plugin = plugin;
    }
#endif
    return paths;
}

Charts::Charts(const Paths &paths, QObject *parent) : QObject(parent), m_paths(paths) {
    m_network.setTransferTimeout(20000);
    m_debounce.setSingleShot(true);
    m_debounce.setInterval(80);
    connect(&m_watcher, &QFileSystemWatcher::fileChanged, this, [this] { m_debounce.start(); });
    connect(&m_watcher, &QFileSystemWatcher::directoryChanged, this, [this] { m_debounce.start(); });
    connect(&m_debounce, &QTimer::timeout, this, &Charts::reload);
    reload();
}

void Charts::reload() {
    // The plugin may create its state folder after this window opens.
    QStringList wanted;
    for (const QString &file : {m_paths.birth, m_paths.people}) {
        QString folder = QFileInfo(file).absolutePath();
        while (!QFileInfo::exists(folder) && folder != "/")
            folder = QFileInfo(folder).absolutePath();
        if (folder != "/" && !wanted.contains(folder))
            wanted << folder;
        if (QFileInfo::exists(file))
            wanted << file;
    }
    const auto watched = m_watcher.files() + m_watcher.directories();
    for (const auto &path : watched)
        if (!wanted.contains(path))
            m_watcher.removePath(path);
    for (const auto &path : std::as_const(wanted))
        if (!watched.contains(path))
            m_watcher.addPath(path);

    QVariantList others;
    QJsonObject file;
    m_broken = !readSafely(m_paths.people, file);
    const QJsonArray saved = file.value("people").toArray();
    for (const QJsonValue &value : saved)
        if (const QVariantMap person = readPerson(value.toObject(), false); !person.isEmpty() && !person.value("id").toString().isEmpty())
            others << person;
    QCollator order;
    order.setCaseSensitivity(Qt::CaseInsensitive);
    std::stable_sort(others.begin(), others.end(), [&](const QVariant &a, const QVariant &b) {
        return order.compare(a.toMap().value("name").toString(), b.toMap().value("name").toString()) < 0;
    });
    if (const QVariantMap you = readPerson(QJsonDocument::fromJson(readFile(m_paths.birth, 100000)).object(), true); !you.isEmpty())
        others.prepend(you);

    QVariantMap texts;
    const QJsonObject all = QJsonDocument::fromJson(readFile(m_paths.plugin + "/i18n/en.json", 2000000)).object();
    for (auto it = all.begin(); it != all.end(); ++it)
        if (it.key().startsWith("natal.") || it.key().startsWith("about.") || it.key().startsWith("area."))
            texts.insert(it.key(), tidy(it.value(), 600));
    if (others != m_people || texts != m_words) {
        m_people = others;
        m_words = texts;
        emit changed();
    }
}

#ifdef Q_OS_WIN
// The day the towns of a zone stopped keeping their own time, as the time zone
// database has it. The rest of the world did around 1890.
static QDate townTimeUntil(const QByteArray &zone) {
    if (zone == "UTC" || zone.startsWith("Etc/"))
        return {1, 1, 1};
    static const QHash<QByteArray, int> days{
        {"America/New_York", 18831119}, {"America/Chicago", 18831119}, {"America/Denver", 18831119}, {"America/Los_Angeles", 18831119},
        {"America/Phoenix", 18831118}, {"America/Detroit", 19050101}, {"America/Toronto", 18950101}, {"America/Halifax", 19020615},
        {"America/Winnipeg", 18870716}, {"America/Vancouver", 18840101}, {"America/Mexico_City", 19220101}, {"America/Sao_Paulo", 19140101},
        {"America/Argentina/Buenos_Aires", 18941031}, {"America/Bogota", 18840313}, {"America/Lima", 19080728}, {"America/Santiago", 18900101},
        {"Europe/London", 18471201}, {"Europe/Dublin", 18800802}, {"Europe/Lisbon", 19120101}, {"Europe/Madrid", 19010101},
        {"Europe/Paris", 18910316}, {"Europe/Brussels", 18800101}, {"Europe/Amsterdam", 18800101}, {"Europe/Berlin", 18930401},
        {"Europe/Zurich", 18530716}, {"Europe/Vienna", 18930401}, {"Europe/Prague", 18500101}, {"Europe/Budapest", 18901101},
        {"Europe/Rome", 18661212}, {"Europe/Copenhagen", 18930401}, {"Europe/Oslo", 18930401}, {"Europe/Stockholm", 18930401},
        {"Europe/Helsinki", 18780531}, {"Europe/Warsaw", 18800101}, {"Europe/Athens", 18950914}, {"Europe/Istanbul", 18800101},
        {"Europe/Moscow", 18800101}, {"Europe/Kyiv", 18800101}, {"Europe/Bucharest", 18911001}, {"Africa/Cairo", 19001001},
        {"Africa/Johannesburg", 18920208}, {"Africa/Lagos", 19140101}, {"Asia/Tokyo", 18880101}, {"Asia/Seoul", 19080401},
        {"Asia/Shanghai", 19010101}, {"Asia/Hong_Kong", 19041030}, {"Asia/Singapore", 19010101}, {"Asia/Manila", 18990907},
        {"Asia/Kolkata", 18540628}, {"Asia/Jakarta", 18670810}, {"Asia/Tehran", 19160101}, {"Asia/Jerusalem", 18800101},
        {"Australia/Sydney", 18950201}, {"Australia/Melbourne", 18950201}, {"Australia/Brisbane", 18950101}, {"Australia/Adelaide", 18950201},
        {"Australia/Perth", 18951201}, {"Pacific/Auckland", 18681102}, {"Pacific/Honolulu", 18960114}};
    const int day = days.value(zone, 18900101);
    return {day / 10000, day / 100 % 100, day % 100};
}
#endif

QVariantMap Charts::moment(const QString &dateText, const QString &timeText, const QVariantMap &place, bool you) const {
    const auto bad = [](const char *what) { return QVariantMap{{"problem", what}}; };
    const QDate date = readDate(dateText, you ? 1900 : 1600);
    if (!date.isValid())
        return bad("date");
    const QTime time = readTime(timeText);
    if (!timeText.trimmed().isEmpty() && !time.isValid())
        return bad("time");
    if (!wholePlace(QJsonObject::fromVariantMap(place)))
        return bad("place");
    const QTimeZone zone(place.value("zone").toString().toUtf8());
    const QTime clock = time.isValid() ? time : QTime(12, 0);
    QDateTime moment(date, clock, zone);
    // Before a country set its clocks to one time, each town kept its own.
    bool localMean = moment.timeZoneAbbreviation() == "LMT";
#ifdef Q_OS_WIN
    // Windows has no record of when a country left its towns' own time, and
    // answers with today's offset.
    localMean = localMean || date < townTimeUntil(zone.id());
#endif
    if (moment.isValid() && localMean)
        return {{"ms", double(QDateTime(date, clock, QTimeZone::UTC).toMSecsSinceEpoch()) - place.value("longitude").toDouble() * 240000}};
    // An hour the clocks skipped that night comes out as another time.
    if (!moment.isValid() || moment.time() != clock || moment.date() != date)
        return bad("zone");
    return {{"ms", double(moment.toMSecsSinceEpoch())}};
}

bool Charts::write(const QString &path, const QByteArray &json) const {
    // Birth details are for this user's eyes only.
    const QString folder = QFileInfo(path).path();
    if (!QFileInfo::exists(folder)) {
        if (!QDir().mkpath(folder))
            return false;
        QFile::setPermissions(folder, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
    }
    return saveWhole(path, json, true);
}

bool Charts::writePeople(const QVariantList &others) const {
    QJsonArray list;
    for (const QVariant &value : others) {
        QVariantMap person = value.toMap();
        // Only the famous can lack a place, and then without made-up numbers.
        if (person.value("zone").toString().isEmpty())
            for (const char *key : {"zone", "latitude", "longitude"})
                person.remove(key);
        for (const char *key : {"you", "complete"})
            person.remove(key);
        list << QJsonObject::fromVariantMap(person);
    }
    return write(m_paths.people, QJsonDocument(QJsonObject{{"people", list}}).toJson());
}

QVariantMap Charts::save(const QVariantMap &person) {
    const QString id = person.value("id").toString();
    const bool you = id == "you";
    const QString name = person.value("name").toString().simplified().left(60);
    if (!you && name.isEmpty())
        return {{"problem", "name"}};
    const QVariantMap place = person.value("place").toMap();
    const QVariantMap when = moment(person.value("date").toString(), person.value("time").toString(), place, you);
    if (when.contains("problem"))
        return when;

    const QTime time = readTime(person.value("time").toString());
    QVariantMap entry{{"date", readDate(person.value("date").toString(), 1600).toString(Qt::ISODate)},
                      {"time", time.isValid() ? time.toString("HH:mm") : QString()}, {"timeKnown", time.isValid()},
                      {"place", place.value("name").toString().left(200)}, {"zone", place.value("zone")},
                      {"latitude", place.value("latitude").toDouble()}, {"longitude", place.value("longitude").toDouble()},
                      {"ms", when.value("ms")}};
    bool written = false;
    if (you) {
        // The plugin's own format.
        entry["sunSign"] = person.value("sunSign").toString();
        written = write(m_paths.birth, QJsonDocument(QJsonObject::fromVariantMap(entry)).toJson());
    } else {
        // Somebody added in another window since is kept.
        const auto lock = hold(m_paths.people);
        reload();
        if (m_broken)
            return {{"problem", "broken"}};
        if (!lock)
            return {{"problem", "disk"}};
        entry["id"] = id.isEmpty() ? QUuid::createUuid().toString(QUuid::WithoutBraces) : id;
        entry["name"] = name;
        QVariantList others;
        for (const QVariant &value : std::as_const(m_people))
            if (const QVariantMap other = value.toMap(); !other.value("you").toBool()) {
                if (other.value("id") == id)
                    entry["famous"] = other.value("famous");
                else
                    others << other;
            }
        written = writePeople(others << entry);
    }
    if (!written)
        return {{"problem", "disk"}};
    reload();
    return {{"id", you ? QVariant("you") : entry.value("id")}};
}

bool Charts::remove(const QString &id) {
    const auto lock = hold(m_paths.people);
    reload();
    if (!lock || m_broken)
        return false;
    QVariantList others;
    for (const QVariant &value : std::as_const(m_people))
        if (const QVariantMap person = value.toMap(); !person.value("you").toBool() && person.value("id") != id)
            others << person;
    const bool done = writePeople(others);
    reload();
    return done;
}

QString Charts::towns() const {
    const QString file = m_paths.plugin + "/data/cities.tsv";
    // The one that comes with Almanac is packed.
    return QString::fromUtf8(QFileInfo::exists(file) ? readFile(file, 60000000) : qUncompress(readFile(file + ".z", 20000000)));
}

QNetworkReply *Charts::ask(const QList<QPair<QString, QString>> &query) {
    m_trouble.clear();
    QUrl url(m_paths.wikidata);
    QUrlQuery items;
    for (const auto &[key, value] : query)
        items.addQueryItem(key, QString::fromUtf8(QUrl::toPercentEncoding(value)));
    url.setQuery(items);
    auto request = asAlmanac(url);
    QNetworkReply *reply = m_network.get(request);
    limitAnswer(reply, 1000000);
    connect(reply, &QNetworkReply::finished, reply, &QObject::deleteLater);
    m_reply = reply;
    emit foundChanged();
    return reply;
}

QJsonDocument Charts::answer(QNetworkReply *reply) {
    if (reply != m_reply)
        return {};
    const auto result = reply->error() == QNetworkReply::NoError ? QJsonDocument::fromJson(reply->readAll()) : QJsonDocument();
    if (!result.isObject() || result.object().contains("error")) {
        m_retry.failed(reply);
        settle("network");
        return {};
    }
    m_retry.success();
    return result;
}

void Charts::settle(const QString &trouble) {
    m_reply.clear();
    m_trouble = trouble;
    emit foundChanged();
}

void Charts::clearSearch() {
    if (m_reply) {
        auto reply = m_reply.data();
        m_reply.clear();
        reply->abort();
    }
    m_found.clear();
    settle({});
}

void Charts::search(const QString &name) {
    if (busy())
        return;
    if (!m_retry.ready())
        return settle("network");
    m_found.clear();
    // The search has a language of its own; a name is only ever a name.
    QString plain = name;
    plain.replace(QRegularExpression("[^\\p{L}\\p{M}\\p{N}' .-]"), " ");
    plain = plain.simplified().left(80);
    if (plain.size() < 2)
        return clearSearch();
    // People only (P31 Q5) with a date of birth (P569).
    QNetworkReply *reply = ask({{"action", "query"}, {"format", "json"}, {"generator", "search"}, {"gsrlimit", "8"},
                                {"gsrsearch", plain + " haswbstatement:P31=Q5 haswbstatement:P569"},
                                {"prop", "entityterms"}, {"wbetterms", "label|description"}, {"uselang", "en"}});
    connect(reply, &QNetworkReply::finished, this, [this, reply] {
        const auto result = answer(reply);
        if (result.isNull())
            return;
        const QJsonObject pages = result.object().value("query").toObject().value("pages").toObject();
        QList<QPair<int, QVariantMap>> ranked;
        static const QRegularExpression shape("^Q[0-9]{1,12}$");
        for (const QJsonValue &value : pages) {
            const QJsonObject page = value.toObject(), terms = page.value("entityterms").toObject();
            const QString id = page.value("title").toString(), label = tidy(terms.value("label").toArray().at(0), 60);
            if (shape.match(id).hasMatch() && !label.isEmpty())
                ranked << qMakePair(page.value("index").toInt(), QVariantMap{{"id", id}, {"name", label}, {"about", tidy(terms.value("description").toArray().at(0), 140)}});
        }
        std::sort(ranked.begin(), ranked.end(), [](const auto &a, const auto &b) { return a.first < b.first; });
        for (const auto &[index, person] : std::as_const(ranked))
            m_found << person;
        settle(m_found.isEmpty() ? "nobody" : "");
    });
}

static QDate dateFromClaims(const QJsonObject &object) {
    const QJsonArray claims = object.value("claims").toObject().value("P569").toArray();
    static const QRegularExpression shape("^\\+(\\d{4})-(\\d\\d)-(\\d\\d)T");
    QDate best;
    for (const QString rank : {"preferred", "normal"})
        for (const QJsonValue &claim : claims) {
            const QJsonObject value = claim.toObject().value("mainsnak").toObject().value("datavalue").toObject().value("value").toObject();
            const auto match = shape.match(value.value("time").toString());
            // 11 is known to the day.
            if (best.isValid() || claim.toObject().value("rank").toString() != rank || value.value("precision").toInt() != 11 || !match.hasMatch())
                continue;
            const int year = match.captured(1).toInt(), month = match.captured(2).toInt(), day = match.captured(3).toInt();
            best = value.value("calendarmodel").toString().endsWith("/Q1985786") ? QDate(year, month, day, QCalendar(QCalendar::System::Julian)) : QDate(year, month, day);
        }
    return best;
}

QDate Charts::birthDate(const QByteArray &json) {
    return dateFromClaims(QJsonDocument::fromJson(json).object());
}

void Charts::add(const QString &id) {
    if (busy())
        return;
    if (!m_retry.ready())
        return settle("network");
    QVariantMap person;
    for (const QVariant &value : std::as_const(m_found))
        if (value.toMap().value("id") == id)
            person = value.toMap();
    if (person.isEmpty())
        return;
    QNetworkReply *reply = ask({{"action", "wbgetclaims"}, {"format", "json"}, {"entity", id}, {"property", "P569"}});
    connect(reply, &QNetworkReply::finished, this, [this, reply, id, person] {
        const auto result = answer(reply);
        if (result.isNull())
            return;
        const QDate date = dateFromClaims(result.object());
        if (!date.isValid() || date.year() < 1600 || date > QDate::currentDate())
            return settle("nodate");
        // Children of the famous are in there too, and are left alone.
        if (date.addYears(18) > QDate::currentDate())
            return settle("young");
        const auto lock = hold(m_paths.people);
        reload();
        if (!lock || m_broken)
            return settle("disk");
        QVariantList others;
        for (const QVariant &value : std::as_const(m_people))
            if (!value.toMap().value("you").toBool() && value.toMap().value("id") != id)
                others << value;
        others << QVariantMap{{"id", id}, {"name", person.value("name")}, {"date", date.toString(Qt::ISODate)}, {"time", ""},
                              {"timeKnown", false}, {"place", ""}, {"famous", true},
                              {"ms", double(QDateTime(date, QTime(12, 0), QTimeZone::UTC).toMSecsSinceEpoch())}};
        if (!writePeople(others))
            return settle("disk");
        m_found.clear();
        settle({});
        reload();
        emit added(id);
    });
}
