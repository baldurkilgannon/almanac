#pragma once

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>

// Almanac runs on any desktop. On Omarchy it also goes with the bar plugins, the
// desktop's theme and its language; elsewhere none of that is looked for or shown.
inline bool onOmarchy() { return QFileInfo::exists(QDir::homePath() + "/.config/omarchy"); }

// The cards, words, towns and colors that come with Almanac: beside an installed
// one in share/almanac, or in the source folder of one run from build/.
inline QString bundled() {
    const QString here = QCoreApplication::applicationDirPath();
    for (const char *folder : {"/../share/almanac", "/../data", "/../../data"})
        if (QFileInfo::exists(here + folder + "/tarot"))
            return QDir::cleanPath(here + folder);
    return {};
}
