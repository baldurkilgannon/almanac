#pragma once

#include "app/paths.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>

// Almanac runs on any desktop. On Omarchy it also goes with the bar plugins, the
// desktop's theme and its language; elsewhere none of that is looked for or shown.
#ifdef Q_OS_WIN
inline bool onOmarchy() { return false; }
#else
inline bool onOmarchy() { return QFileInfo::exists(Places::omarchyConfig()); }
#endif

// The cards, words, towns and colors that come with Almanac: beside an installed
// one in share/almanac, or in the source folder of one run from build/.
inline QString bundled() {
    const QString here = QCoreApplication::applicationDirPath();
#ifdef Q_OS_WIN
    if (QFileInfo::exists(here + "/share/almanac/tarot"))
        return here + "/share/almanac";
#endif
    for (const char *folder : {"/../share/almanac", "/../data", "/../../data"})
        if (QFileInfo::exists(here + folder + "/tarot"))
            return QDir::cleanPath(here + folder);
    return {};
}
