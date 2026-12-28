#include "backend.h"

#include "decks.h"
#include "desktop.h"
#include "jsonfile.h"

#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QUrl>

namespace {

const QStringList names{"tarot", "horoscope", "moon"};

QString idOf(const QString &name) { return "baldur." + name; }

// Without the plugins: what each can be set to here, as they have it from the start.
const QMap<QString, QVariantMap> &plain() {
    static const QMap<QString, QVariantMap> settings{
        {"tarot", {}}, {"horoscope", {{"wheelColors", "plain"}, {"lines", true}}}, {"moon", {{"hemisphere", "north"}}}};
    return settings;
}

// The widget's entry on the bar, in whichever section it is; empty without one.
QJsonObject entryOnBar(const QJsonObject &shell, const QString &id) {
    const QJsonObject layout = shell.value("bar").toObject().value("layout").toObject();
    for (const QJsonValue &section : layout)
        for (const QJsonValue &entry : section.toArray())
            if (entry.toObject().value("id").toString() == id)
                return entry.toObject();
    return {};
}

} // namespace

Backend::Paths Backend::userPaths() {
    const QString home = QDir::homePath();
    const QString data = qEnvironmentVariable("XDG_DATA_HOME", home + "/.local/share");
    if (!onOmarchy())
        return {{}, {}, data + "/almanac/decks", {}, {}, qEnvironmentVariable("XDG_CONFIG_HOME", home + "/.config") + "/almanac/options.json", bundled()};
    return {home + "/.config/omarchy/shell.json", home + "/.config/omarchy/plugins", data + "/baldur.tarot/decks",
            "omarchy", {}, {}, bundled()};
}

Backend::Backend(const Paths &paths, QObject *parent) : QObject(parent), m_paths(paths) {
    // One change touches several files; read them once they have settled.
    m_debounce.setSingleShot(true);
    m_debounce.setInterval(80);
    connect(&m_debounce, &QTimer::timeout, this, &Backend::reload);
    connect(&m_watcher, &QFileSystemWatcher::fileChanged, &m_debounce, qOverload<>(&QTimer::start));
    connect(&m_watcher, &QFileSystemWatcher::directoryChanged, &m_debounce, qOverload<>(&QTimer::start));

    m_timeout.setSingleShot(true);
    m_timeout.setInterval(15000);
    connect(&m_timeout, &QTimer::timeout, &m_process, &QProcess::kill);
    connect(&m_process, &QProcess::finished, this, [this](int code, QProcess::ExitStatus status) {
        const QString said = QString::fromUtf8(m_process.readAllStandardError()).trimmed().left(300);
        const bool worked = status == QProcess::NormalExit && code == 0;
        finish(worked ? QString() : said.isEmpty() ? QString("omarchy: %1").arg(code) : said);
    });
    connect(&m_process, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        // Any other error is followed by finished().
        if (error == QProcess::FailedToStart)
            finish(m_process.errorString());
    });
    reload();
}

Backend::~Backend() {
    m_process.disconnect(this);
    // A change already asked for is let through rather than cut off.
    if (m_process.state() != QProcess::NotRunning)
        m_process.waitForFinished(3000);
}

QString Backend::deck() const {
    const QString asked = m_plugins.value("tarot").toMap().value("settings").toMap().value("deck").toString();
    QString first, fallback;
    for (const QVariant &deck : m_decks) {
        const QString slug = deck.toMap().value("slug").toString();
        if (slug == asked)
            return slug;
        if (first.isEmpty())
            first = slug;
        if (slug == Decks::Default)
            fallback = slug;
    }
    return fallback.isEmpty() ? first : fallback;
}

// The plugin's decks and readings, or those that come with Almanac.
QString Backend::tarot() const {
    const QString plugin = m_paths.plugins + "/" + idOf("tarot");
    return (omarchy() && QFileInfo::exists(plugin)) || m_paths.bundle.isEmpty() ? plugin : m_paths.bundle + "/tarot";
}

void Backend::reload() {
    const QJsonObject shell = readObject(omarchy() ? m_paths.shellFile : m_paths.own);
    QVariantMap plugins;
    for (const QString &name : names) {
        if (!omarchy()) {
            QVariantMap settings = plain()[name];
            const QJsonObject saved = shell.value(name).toObject();
            for (auto it = settings.begin(); it != settings.end(); ++it)
                if (saved.value(it.key()).toVariant().typeId() == it.value().typeId())
                    it.value() = saved.value(it.key()).toVariant();
            const QStringList supports = settings.keys();
            plugins[name] = QVariantMap{{"installed", true}, {"onBar", true}, {"version", QString()}, {"settings", settings}, {"supports", supports}};
            continue;
        }
        const QJsonObject manifest = readObject(m_paths.plugins + "/" + idOf(name) + "/manifest.json");
        const QJsonObject widget = manifest.value("barWidget").toObject();
        const QJsonObject entry = entryOnBar(shell, idOf(name));
        QStringList supports;
        for (const QJsonValue &setting : widget.value("schema").toArray())
            supports << setting.toObject().value("key").toString();
        QVariantMap settings = widget.value("defaults").toObject().toVariantMap();
        for (auto it = entry.begin(); it != entry.end(); ++it)
            if (supports.contains(it.key()) && !it.value().isNull())
                settings[it.key()] = it.value().toVariant();
        plugins[name] = QVariantMap{
            {"installed", manifest.value("id").toString() == idOf(name)},
            {"onBar", !entry.isEmpty()},
            {"version", manifest.value("version").toString()},
            {"settings", settings},
            {"supports", supports},
        };
    }
    const QVariantList decks = Decks::list({tarot() + "/decks", m_paths.decks});
    watch();
    const QVariantMap texts = Decks::texts(tarot() + "/i18n/en.json");
    if (plugins == m_plugins && decks == m_decks && texts == m_cardTexts)
        return;
    m_plugins = plugins;
    m_decks = decks;
    m_cardTexts = texts;
    emit changed();
}

// Files are replaced rather than rewritten, and folders come and go, so the
// watch is set again after every change, on the nearest folder that exists.
void Backend::watch() {
    QStringList wanted{m_paths.decks};
    if (omarchy())
        wanted << m_paths.shellFile << QFileInfo(m_paths.shellFile).path() << m_paths.plugins;
    for (const QString &name : omarchy() ? names : QStringList())
        wanted << m_paths.plugins + "/" + idOf(name) << m_paths.plugins + "/" + idOf(name) + "/manifest.json";
    for (const QString &root : {tarot() + "/decks", m_paths.decks}) {
        wanted << root;
        for (const QFileInfo &folder : QDir(root).entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot))
            wanted << folder.filePath() << folder.filePath() + "/cards" << folder.filePath() + "/deck.json";
    }
    QStringList paths;
    for (QString path : std::as_const(wanted)) {
        while (!QFileInfo::exists(path) && path != "/")
            path = QFileInfo(path).path();
        if (path != "/" && !paths.contains(path))
            paths << path;
    }
    const QStringList watched = m_watcher.files() + m_watcher.directories();
    for (const QString &path : watched)
        if (!paths.contains(path))
            m_watcher.removePath(path);
    for (const QString &path : std::as_const(paths))
        if (!watched.contains(path))
            m_watcher.addPath(path);
}

void Backend::set(const QString &plugin, const QString &key, const QVariant &value) {
    const QVariantMap about = m_plugins.value(plugin).toMap();
    if (!about.value("onBar").toBool() || !about.value("supports").toStringList().contains(key))
        return;
    if (m_queue.isEmpty() && about.value("settings").toMap().value(key) == value)
        return;
    if (!omarchy()) {
        QJsonObject own = readObject(m_paths.own), part = own.value(plugin).toObject();
        part[key] = QJsonValue::fromVariant(value);
        own[plugin] = part;
        writeObject(m_paths.own, own);
        reload();
        return;
    }
    // A lone value isn't a JSON document, so write it as a list of one.
    QByteArray json = QJsonDocument(QJsonArray{QJsonValue::fromVariant(value)}).toJson(QJsonDocument::Compact);
    json = json.mid(1, json.size() - 2);
    run({"bar", "set", idOf(plugin), key, QString::fromUtf8(json), "--json"});
}

void Backend::putOnBar(const QString &plugin) {
    if (omarchy() && names.contains(plugin))
        run({"plugin", "enable", idOf(plugin)});
}

void Backend::openDecksFolder() {
    if (!QDir().mkpath(m_paths.decks) || !(m_paths.opener.isEmpty() ? QDesktopServices::openUrl(QUrl::fromLocalFile(m_paths.decks)) : QProcess::startDetached(m_paths.opener, {m_paths.decks})))
        setProblem(m_paths.decks);
}

void Backend::run(const QStringList &arguments) {
    m_queue << arguments;
    if (m_queue.size() == 1)
        next();
}

void Backend::next() {
    m_timeout.start();
    m_process.start(m_paths.omarchy, m_queue.constFirst());
}

void Backend::finish(const QString &problem) {
    m_timeout.stop();
    m_queue.removeFirst();
    setProblem(problem);
    // A failed change leaves the file as it was, and a control that moved has
    // to be told to go back.
    if (!problem.isEmpty())
        emit changed();
    if (!m_queue.isEmpty())
        next();
}

void Backend::setProblem(const QString &problem) {
    if (problem == m_problem)
        return;
    m_problem = problem;
    emit problemChanged();
}
