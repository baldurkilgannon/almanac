#pragma once

#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QQuickItem>
#include <QTemporaryDir>
#include <QtTest>

#include <functional>

// The tests of one part of the app, in the file of that name: weather_tests.cpp has "weather".
struct Part {
    QString name;
    std::function<QObject *()> make;
    static QList<Part> &all() {
        static QList<Part> parts;
        return parts;
    }
};
// Puts a class of tests on the list that main.cpp runs.
#define ALMANAC_PART(name, Class) static const bool listed = (Part::all().append({name, [] { return new Class; }}), true);

inline bool write(const QString &path, const QByteArray &contents) {
    QFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(contents) == contents.size();
}

#ifndef Q_OS_WIN
inline int lines(const QString &path) {
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll().count('\n') : 0;
}
#endif

// The window's item with this objectName. What a Repeater, ListView or Loader
// makes isn't a QObject child of the window, so findChild never finds it; walk
// the items instead. Popups aren't items: find those with findChild.
inline QQuickItem *item(QQuickItem *from, const QString &name) {
    for (auto *child : from->childItems()) {
        if (child->objectName() == name)
            return child;
        if (auto *found = item(child, name))
            return found;
    }
    return nullptr;
}

inline QJsonObject readCatalog(const QString &path) {
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? QJsonDocument::fromJson(file.readAll()).object() : QJsonObject();
}
