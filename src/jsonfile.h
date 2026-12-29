#pragma once

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLockFile>
#include <QSaveFile>

#include <memory>

inline QJsonObject readObject(const QString &path) {
    QFile file(path);
    return file.open(QIODevice::ReadOnly) && file.size() < 5000000 ? QJsonDocument::fromJson(file.readAll()).object() : QJsonObject();
}

// False for a file that is there but can't be read as one, which nobody should write over.
inline bool readSafely(const QString &path, QJsonObject &object) {
    object = {};
    QFile file(path);
    if (!file.exists())
        return true;
    if (!file.open(QIODevice::ReadOnly))
        return false;
    const auto document = QJsonDocument::fromJson(file.readAll());
    object = document.object();
    return document.isObject();
}

// Held while a file is read, changed and written, so two windows don't undo each
// other. Empty if it can't be had, as in a folder that can't be written to.
inline std::unique_ptr<QLockFile> hold(const QString &path) {
    QDir().mkpath(QFileInfo(path).path());
    auto lock = std::make_unique<QLockFile>(path + ".lock");
    return lock->tryLock(2000) ? std::move(lock) : nullptr;
}

inline bool writeObject(const QString &path, const QJsonObject &object) {
    QDir().mkpath(QFileInfo(path).path());
    QSaveFile file(path);
    const auto data = QJsonDocument(object).toJson(QJsonDocument::Compact);
    return file.open(QIODevice::WriteOnly) && file.write(data) == data.size() && file.commit();
}

// Files in the Windows profile inherit its ACL. Qt's permission bits there
// only change the read-only attribute.
inline bool ownerOnly(QSaveFile &file) {
#ifdef Q_OS_WIN
    Q_UNUSED(file)
    return true;
#else
    return file.setPermissions(QFile::ReadOwner | QFile::WriteOwner);
#endif
}
