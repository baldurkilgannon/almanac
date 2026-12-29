#include "tarot/decks.h"

#include <QColor>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QMap>
#include <QRegularExpression>
#include <QUrl>

#include <algorithm>

namespace {

QString words(const QJsonValue &value, int limit) {
    QString text = value.toString();
    for (QChar &c : text)
        if (c.category() == QChar::Other_Control)
            c = ' ';
    return text.trimmed().left(limit);
}

QString color(const QJsonObject &colors, const QString &key, const QString &fallback) {
    static const QRegularExpression hex("^#[0-9a-fA-F]{6}$");
    const QString given = colors.value(key).toString();
    return hex.match(given).hasMatch() ? given : fallback;
}

} // namespace

QVariantMap Decks::texts(const QString &file) {
    QFile catalog(file);
    if (!catalog.open(QIODevice::ReadOnly) || catalog.size() > 2000000)
        return {};
    static const QRegularExpression card("^(major|wands|cups|swords|pentacles)-[0-9]{2}\\.");
    const QJsonObject all = QJsonDocument::fromJson(catalog.readAll()).object();
    QVariantMap texts;
    for (auto it = all.begin(); it != all.end(); ++it)
        if (card.match(it.key()).hasMatch())
            texts.insert(it.key(), words(it.value(), 600));
    return texts;
}

QStringList Decks::cardIds() {
    QStringList ids;
    for (int i = 0; i < 22; ++i)
        ids << QStringLiteral("major-%1").arg(i, 2, 10, QChar('0'));
    for (const char *suit : {"wands", "cups", "swords", "pentacles"})
        for (int i = 1; i <= 14; ++i)
            ids << QStringLiteral("%1-%2").arg(suit).arg(i, 2, 10, QChar('0'));
    return ids;
}

QVariantMap Decks::read(const QString &folder) {
    static const QRegularExpression slugShape("^[a-z0-9][a-z0-9-]{0,63}$");
    static const QRegularExpression pictureShape("^[A-Za-z0-9_-]+\\.(jpg|jpeg|png|webp)$");
    const QString slug = QDir(folder).dirName();
    QFile file(folder + "/deck.json");
    if (!slugShape.match(slug).hasMatch() || file.size() >= 1000000 || !file.open(QIODevice::ReadOnly))
        return {};
    const QJsonObject raw = QJsonDocument::fromJson(file.readAll()).object();
    if (raw.value("schemaVersion").toInt() != 1)
        return {};

    QString extension = raw.value("extension").toString();
    if (!QStringList{"jpg", "jpeg", "png", "webp"}.contains(extension))
        extension = "jpg";
    const double aspect = raw.value("aspect").toDouble();
    const QString back = raw.value("back").toString();
    const QString name = words(raw.value("name"), 60);
    const QJsonObject colors = raw.value("colors").toObject();

    QStringList cards;
    int missing = 0;
    for (const QString &id : cardIds()) {
        const QString path = folder + "/cards/" + id + "." + extension;
        const bool there = QFile::exists(path);
        missing += !there;
        cards << (there ? QUrl::fromLocalFile(path).toString(QUrl::FullyEncoded) : QString());
    }
    // A deck can word some cards its own way.
    QVariantMap readings;
    static const QRegularExpression readingShape("^[a-z]+-[0-9]{2}\\.(name|(up|down)\\.(key|text|ask))$");
    const QJsonObject given = raw.value("readings").toObject();
    for (auto it = given.begin(); it != given.end(); ++it)
        if (const QString text = words(it.value(), 600); readingShape.match(it.key()).hasMatch() && !text.isEmpty())
            readings.insert(it.key(), text);
    const bool hasBack = pictureShape.match(back).hasMatch() && QFile::exists(folder + "/" + back);
    return {
        {"slug", slug},
        {"name", name.isEmpty() ? slug : name},
        {"artist", words(raw.value("artist"), 120)},
        {"license", words(raw.value("license"), 120)},
        {"aspect", aspect >= 0.4 && aspect <= 1 ? aspect : 0.625},
        {"back", hasBack ? QUrl::fromLocalFile(folder + "/" + back).toString(QUrl::FullyEncoded) : QString()},
        {"card", color(colors, "card", "#07090e")},
        {"line", color(colors, "line", "#8db4e2")},
        {"cards", cards},
        {"missing", missing},
        {"readings", readings},
    };
}

QVariantList Decks::list(const QStringList &roots) {
    QMap<QString, QVariantMap> found;
    for (const QString &root : roots)
        for (const QFileInfo &folder : QDir(root).entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot))
            if (const QVariantMap deck = read(folder.absoluteFilePath()); !deck.isEmpty())
                found[deck.value("slug").toString()] = deck;
    QVariantList decks;
    for (const QVariantMap &deck : std::as_const(found))
        decks << deck;
    std::stable_sort(decks.begin(), decks.end(), [](const QVariant &a, const QVariant &b) {
        return QString::localeAwareCompare(a.toMap().value("name").toString(), b.toMap().value("name").toString()) < 0;
    });
    return decks;
}
