#pragma once

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>

inline QJsonObject readObject(const QString &path) {
    QFile file(path);
    return file.open(QIODevice::ReadOnly) && file.size() < 5000000 ? QJsonDocument::fromJson(file.readAll()).object() : QJsonObject();
}

inline void writeObject(const QString &path, const QJsonObject &object) {
    QDir().mkpath(QFileInfo(path).path());
    QSaveFile file(path);
    const auto data = QJsonDocument(object).toJson(QJsonDocument::Compact);
    if (file.open(QIODevice::WriteOnly) && file.write(data) == data.size())
        file.commit();
}
