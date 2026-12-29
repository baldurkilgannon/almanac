#pragma once

#include <QDir>
#include <QStandardPaths>

namespace Places {
// Omarchy uses fixed paths even when the XDG directories have moved.
inline QString omarchyConfig() { return QDir::homePath() + "/.config/omarchy"; }
inline QString omarchyState() { return QDir::homePath() + "/.local/state/omarchy"; }

#ifdef Q_OS_WIN
inline QString config() {
    return QDir::fromNativeSeparators(qEnvironmentVariable("APPDATA", QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation))) + "/Almanac";
}
inline QString data() { return config(); }
inline QString state() { return config(); }
inline QString cache() {
    return QDir::fromNativeSeparators(qEnvironmentVariable("LOCALAPPDATA", QStandardPaths::writableLocation(QStandardPaths::GenericCacheLocation))) + "/Almanac";
}
#else
inline QString config(const QString &name = "almanac") { return qEnvironmentVariable("XDG_CONFIG_HOME", QDir::homePath() + "/.config") + "/" + name; }
inline QString data(const QString &name = "almanac") { return qEnvironmentVariable("XDG_DATA_HOME", QDir::homePath() + "/.local/share") + "/" + name; }
inline QString state(const QString &name = "almanac") { return qEnvironmentVariable("XDG_STATE_HOME", QDir::homePath() + "/.local/state") + "/" + name; }
inline QString cache() { return qEnvironmentVariable("XDG_CACHE_HOME", QDir::homePath() + "/.cache") + "/almanac"; }
#endif
}
