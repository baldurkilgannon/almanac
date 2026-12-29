#pragma once

#include "testing.h"

#include "app/backend.h"
#include "tarot/decks.h"

#include <QDir>
#include <QImage>

#ifndef Q_OS_WIN
// A hyprctl that answers with response.json beside it and counts its calls.
inline QString fakeHyprctl(const QString &directory) {
    const QString command = directory + "/hyprctl";
    write(command, "#!/bin/bash\necho >> '" + directory.toUtf8() + "/calls'\ncat '" + directory.toUtf8()
                       + "/response.json'\n");
    QFile::setPermissions(command, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
    return command;
}
#endif

// A deck folder with 78 one-pixel cards.
inline bool makeDeck(const QString &folder, const QByteArray &json) {
    QImage pixel(1, 1, QImage::Format_RGB32);
    pixel.fill(Qt::gray);
    bool ok = QDir().mkpath(folder + "/cards");
    for (const QString &id : Decks::cardIds())
        ok = pixel.save(folder + "/cards/" + id + ".jpg") && ok;
    return write(folder + "/deck.json", json) && ok;
}

// A home with the three plugins on the bar, and an omarchy that notes each call
// and writes the setting to shell.json the way the shell does.
struct Desktop {
    QTemporaryDir dir;
    Desktop() {
        const auto plugin = [&](const char *id, const char *widget) {
            const QString folder = dir.path() + "/plugins/baldur." + id;
            QDir().mkpath(folder);
            write(folder + "/manifest.json", QByteArray("{\"id\":\"baldur.") + id + "\",\"version\":\"1.0.0\",\"barWidget\":" + widget + "}");
        };
        plugin("tarot", R"({"defaults":{"reversals":true,"deck":"rider-waite-smith"},"schema":[{"key":"reversals"},{"key":"deck"}]})");
        plugin("horoscope", R"({"defaults":{"opensOn":"today","wheelColors":"plain","lines":true,"reasons":true},"schema":[{"key":"opensOn"},{"key":"wheelColors"},{"key":"lines"},{"key":"reasons"}]})");
        plugin("moon", R"({"defaults":{"hemisphere":"north"},"schema":[{"key":"hemisphere"}]})");
        makeDeck(dir.path() + "/plugins/baldur.tarot/decks/rider-waite-smith", R"({"schemaVersion":1,"name":"Rider-Waite-Smith"})");
        QDir().mkpath(dir.path() + "/plugins/baldur.tarot/i18n");
        write(dir.path() + "/plugins/baldur.tarot/i18n/en.json", R"({"tab":"No card","major-00.name":"The Fool","major-00.up.key":"A leap","major-00.up.text":"Pack light.","major-00.up.ask":"Why not?","major-00.down.key":"Cold feet","major-00.down.text":"Wait.","major-77.nothing":3,"cups-14.name":"King of Cups"})");
        write(dir.path() + "/shell.json", R"({"bar":{"layout":{"center":[{"id":"baldur.moon"},{"id":"baldur.tarot"}],"right":[{"id":"baldur.horoscope"}]}}})");
#ifndef Q_OS_WIN
        write(paths().omarchy, "#!/bin/bash\ncd '" + dir.path().toUtf8() + "'\necho \"$*\" >> calls\n"
            "jq --arg id \"$3\" --arg key \"$4\" --argjson value \"$5\" '(.bar.layout[][] | select(.id == $id))[$key] = $value' shell.json > new && mv new shell.json\n");
        QFile::setPermissions(paths().omarchy, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
#endif

    }
    Backend::Paths paths() const {
        return {dir.path() + "/shell.json", dir.path() + "/plugins", dir.path() + "/own", dir.path() + "/omarchy", "true"};
    }
    QStringList calls() const {
        QFile file(dir.path() + "/calls");
        return file.open(QIODevice::ReadOnly) ? QString::fromUtf8(file.readAll()).split('\n', Qt::SkipEmptyParts) : QStringList();
    }
};
