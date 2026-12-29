#include "settings/look.h"

#include "app/desktop.h"

#include "app/jsonfile.h"
#include "settings/theme.h"

#include <QDir>
#include <QFile>
#include <QJsonObject>
#include <QMap>
#include <QRegularExpression>

namespace {

const QStringList roles{"accent", "background", "foreground"};

// Each style, with the title font it suggests.
const QStringList years{"calendar", "wheel", "both"};
const QMap<QString, QString> styles{{"pixel", "Manaspace"}, {"plain", "Inter"}, {"paper", "IM FELL English"}, {"soft", "Nunito"}, {"desktop", "monospace"}};
const QStringList pictureSets{"", "pixel", "line"};
const QList<double> zooms{1, 1.2, 1.4};

bool validSlug(const QString &slug) {
    static const QRegularExpression shape("^[A-Za-z0-9][A-Za-z0-9_-]{0,99}$");
    return shape.match(slug).hasMatch();
}

} // namespace

Look::Paths Look::userPaths() {
    if (!onOmarchy())
        return {Places::config() + "/look.json", {bundled() + "/themes"}};
    // The user's own themes stand in for Omarchy's of the same name.
    return {Places::config() + "/look.json",
            {qEnvironmentVariable("OMARCHY_PATH", "/usr/share/omarchy") + "/themes", Places::omarchyConfig() + "/themes"}};
}

Look::Look(Theme *target, const Paths &paths, QObject *parent) : QObject(parent), m_target(target), m_paths(paths) {
    m_saving.setSingleShot(true);
    m_saving.setInterval(400);
    connect(&m_saving, &QTimer::timeout, this, &Look::save);
    load();
    refresh();
    apply();
}

Look::~Look() {
    if (m_saving.isActive())
        save();
}

void Look::load() {
    const QJsonObject saved = readObject(m_paths.settings);
    // Settings from before there was a setup need none.
    m_started = saved.value("started").toBool(!saved.isEmpty());
    m_narrow = saved.value("narrow").toBool();
    m_alwaysPictures = saved.value("alwaysPictures").toBool();
    m_skyDome = saved.value("skyDome").toBool(true);
    m_turnedDay = saved.value("turnedDay").toInt();
    m_mapKind = saved.value("mapKind").toString() == "metro" ? "metro" : "terrain";
    m_tarot = saved.value("tarot").toBool(true);
    m_astrology = saved.value("astrology").toBool(true);
    m_fishing = saved.value("fishing").toBool(true);
    m_hunting = saved.value("hunting").toBool(true);
    // Before there was a choice it was the wheel, so whoever had settings then keeps it.
    if (const QString year = saved.value("year").toString(saved.isEmpty() ? "calendar" : "wheel"); years.contains(year))
        m_year = year;
    if (const QString style = saved.value("style").toString(); styles.contains(style))
        m_style = style;
    if (const QString set = saved.value("pictures").toString(); pictureSets.contains(set))
        m_pictures = set;
    if (const double zoom = saved.value("zoom").toDouble(1); zooms.contains(zoom))
        m_zoom = zoom;
    if (const QString slug = saved.value("theme").toString(); validSlug(slug))
        m_theme = slug;
    for (const QString &role : roles)
        if (const QColor color(saved.value(role).toString()); color.isValid())
            m_own[role] = color.toRgb();
    if (const QString family = saved.value("titleFont").toString(); titleFonts().contains(family))
        m_titleFont = family;
    if (const QString family = saved.value("textFont").toString(); textFonts().contains(family))
        m_textFont = family;
}

void Look::setStarted(bool started) {
    if (started == m_started)
        return;
    m_started = started;
    save();
    emit startedChanged();
}

void Look::meet(bool known) {
    if (m_started || QFile::exists(m_paths.settings))
        return;
    m_started = known;
    // Kept either way, so that a setup closed halfway is there again next time.
    save();
    emit startedChanged();
}

void Look::setAlwaysPictures(bool enabled) {
    if (enabled == m_alwaysPictures)
        return;
    m_alwaysPictures = enabled;
    save();
    emit alwaysPicturesChanged();
}

void Look::setTurnedDay(int day) {
    if (day == m_turnedDay)
        return;
    m_turnedDay = day;
    save();
    emit turnedDayChanged();
}

void Look::setMapKind(const QString &kind) {
    if (kind == m_mapKind || (kind != "terrain" && kind != "metro"))
        return;
    m_mapKind = kind;
    save();
    emit mapKindChanged();
}

void Look::setSkyDome(bool dome) {
    if (dome == m_skyDome)
        return;
    m_skyDome = dome;
    m_saving.start();
    emit skyDomeChanged();
}

void Look::setNarrow(bool narrow) {
    if (narrow == m_narrow)
        return;
    m_narrow = narrow;
    m_saving.start();
    emit narrowChanged();
}

void Look::save() {
    m_saving.stop();
    QJsonObject settings{{"theme", m_theme}, {"narrow", m_narrow}, {"skyDome", m_skyDome}, {"mapKind", m_mapKind}, {"turnedDay", m_turnedDay}, {"titleFont", m_titleFont}, {"textFont", m_textFont}};
    settings.insert("started", m_started);
    settings.insert("alwaysPictures", m_alwaysPictures);
    settings.insert("tarot", m_tarot);
    settings.insert("astrology", m_astrology);
    settings.insert("fishing", m_fishing);
    settings.insert("hunting", m_hunting);
    settings.insert("year", m_year);
    settings.insert("style", m_style);
    settings.insert("pictures", m_pictures);
    settings.insert("zoom", m_zoom);
    for (auto it = m_own.cbegin(); it != m_own.cend(); ++it)
        settings[it.key()] = it.value().name();
    writeObject(m_paths.settings, settings);
}

QString Look::folderOf(const QString &slug) const {
    for (auto root = m_paths.themes.crbegin(); root != m_paths.themes.crend(); ++root)
        if (const QString folder = *root + "/" + slug; QFile::exists(folder + "/colors.toml"))
            return folder;
    return {};
}

void Look::refresh() {
    QMap<QString, QVariant> found;
    for (const QString &root : m_paths.themes)
        for (const QString &slug : QDir(root).entryList(QDir::Dirs | QDir::NoDotAndDotDot)) {
            if (!validSlug(slug))
                continue;
            const Theme::Palette palette = Theme::readThemeColors(root + "/" + slug + "/colors.toml");
            if (!palette.colors.contains("background") || !palette.colors.contains("foreground"))
                continue;
            QStringList words = slug.split('-', Qt::SkipEmptyParts);
            for (QString &word : words)
                word[0] = word[0].toUpper();
            const QColor text = palette.colors.value("foreground");
            found[slug] = QVariantMap{{"slug", slug}, {"name", words.join(' ')},
                                      {"accent", palette.colors.value("accent", text)},
                                      {"background", palette.colors.value("background")}, {"foreground", text}};
        }
    if (found.values() != m_themes) {
        m_themes = found.values();
        emit themesChanged();
    }
}

void Look::apply() {
    // A theme that has since been removed leaves the desktop's showing.
    const QString folder = m_theme.isEmpty() ? QString() : folderOf(m_theme);
    m_target->setLook(folder.isEmpty() ? QString() : folder + "/colors.toml", m_own);
}

QVariantMap Look::own() const {
    QVariantMap own;
    for (auto it = m_own.cbegin(); it != m_own.cend(); ++it)
        own.insert(it.key(), it.value());
    return own;
}

void Look::setTheme(const QString &slug) {
    if (!slug.isEmpty() && (!validSlug(slug) || folderOf(slug).isEmpty()))
        return;
    // Picking a theme shows that theme, so the colors laid over the last one go.
    m_theme = slug;
    m_own.clear();
    apply();
    m_saving.start();
    emit changed();
}

void Look::setColor(const QString &role, const QColor &color) {
    if (!roles.contains(role) || !color.isValid() || m_own.value(role) == color.toRgb())
        return;
    m_own[role] = QColor(color.rgb());
    apply();
    m_saving.start();
    emit changed();
}

void Look::clearColor(const QString &role) {
    if (m_own.remove(role) == 0)
        return;
    apply();
    m_saving.start();
    emit changed();
}

void Look::setTitleFont(const QString &family) {
    if (family == m_titleFont || !titleFonts().contains(family))
        return;
    // The text follows, unless the user gave it a font of its own.
    if (m_textFont == match(m_titleFont))
        m_textFont = match(family);
    m_titleFont = family;
    m_saving.start();
    emit changed();
}

void Look::setTextFont(const QString &family) {
    if (family == m_textFont || !textFonts().contains(family))
        return;
    m_textFont = family;
    m_saving.start();
    emit changed();
}

QString Look::match(const QString &title) {
    if (title == "Manaspace" || title == "Pixelify Sans" || title == "VT323")
        return "Departure Mono";
    return title == "IM FELL English" ? QString("Literata") : title;
}

void Look::setStyle(const QString &style) {
    if (style == m_style || !styles.contains(style))
        return;
    // Fonts the user picked stay; the last style's own give way to this one's.
    if (const QString old = styles.value(m_style); m_titleFont == old && m_textFont == match(old)) {
        m_titleFont = styles.value(style);
        m_textFont = match(m_titleFont);
    }
    m_style = style;
    m_saving.start();
    emit changed();
}

void Look::setPictures(const QString &pictures) {
    if (pictures == m_pictures || !pictureSets.contains(pictures))
        return;
    m_pictures = pictures;
    m_saving.start();
    emit changed();
}

void Look::setZoom(double zoom) {
    if (zoom == m_zoom || !zooms.contains(zoom))
        return;
    m_zoom = zoom;
    m_saving.start();
    emit changed();
}

void Look::setTarot(bool on) {
    if (on == m_tarot)
        return;
    m_tarot = on;
    m_saving.start();
    emit contentsChanged();
}

void Look::setAstrology(bool on) {
    if (on == m_astrology)
        return;
    m_astrology = on;
    m_saving.start();
    emit contentsChanged();
}

void Look::setFishing(bool on) {
    if (on == m_fishing)
        return;
    m_fishing = on;
    m_saving.start();
    emit contentsChanged();
}

void Look::setHunting(bool on) {
    if (on == m_hunting)
        return;
    m_hunting = on;
    m_saving.start();
    emit contentsChanged();
}

void Look::setYear(const QString &year) {
    if (year == m_year || !years.contains(year))
        return;
    m_year = year;
    m_saving.start();
    emit contentsChanged();
}

// The look alone: which pages are shown stays.
void Look::reset() {
    m_style = "pixel";
    m_pictures.clear();
    m_zoom = 1;
    m_theme.clear();
    m_own.clear();
    m_titleFont = titleFonts().first();
    m_textFont = textFonts().first();
    apply();
    m_saving.start();
    emit changed();
}
