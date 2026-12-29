#pragma once

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLockFile>
#include <QSaveFile>
#include <QThread>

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

// All of it or nothing. On Windows a virus scanner or a backup can hold a file
// for a moment just after it was written, so a refusal there is tried again.
inline bool saveWhole(const QString &path, const QByteArray &data, bool mine = false) {
#ifdef Q_OS_WIN
    const int tries = 6;
#else
    const int tries = 1;
#endif
    for (int i = 0; i < tries; ++i) {
        if (i > 0)
            QThread::msleep(60);
        QSaveFile file(path);
        if (file.open(QIODevice::WriteOnly) && (!mine || ownerOnly(file)) && file.write(data) == data.size() && file.commit())
            return true;
    }
    return false;
}

inline bool writeObject(const QString &path, const QJsonObject &object) {
    QDir().mkpath(QFileInfo(path).path());
    return saveWhole(path, QJsonDocument(object).toJson(QJsonDocument::Compact));
}
