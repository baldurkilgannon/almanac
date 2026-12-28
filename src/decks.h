#pragma once

#include <QJsonObject>
#include <QString>
#include <QVariantList>
#include <QVariantMap>

// Reads the tarot decks the omarchy-tarot plugin can use. The rules are the
// plugin's own (its Decks.js): decks can come from anyone, so anything that is
// not what it should be is dropped or replaced.
namespace Decks {

inline const QString Default = QStringLiteral("rider-waite-smith");

// major-00 to major-21, then 01 to 14 of wands, cups, swords and pentacles.
QStringList cardIds();

// The cards' names and readings in one of the plugin's text files, by key:
// major-00.name, major-00.up.key, .up.text, .up.ask, and the same for down.
QVariantMap texts(const QString &file);

// What QML shows of the deck in this folder, or an empty map if it is no deck.
QVariantMap read(const QString &folder);

// Every deck in these folders, by name. A deck in a later folder replaces one
// of the same folder name in an earlier one.
QVariantList list(const QStringList &roots);

} // namespace Decks
