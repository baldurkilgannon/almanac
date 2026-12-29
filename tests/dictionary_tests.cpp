// The entries and their pictures.

#include "support/services.h"

#include "dictionary/photos.h"

#include <QFile>
#include <QImage>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QSignalSpy>
#include <QTemporaryDir>

#include <memory>

class DictionaryTests : public QObject {
    Q_OBJECT

private slots:
    void pictures() {
        QTemporaryDir dir;
        FakeWeather service;
        PhotoNetwork network(service);
        Photos photos(dir.path(), &network);
        QSignalSpy ready(&photos, &Photos::ready);
        for (const auto url : {"http://static.inaturalist.org/photo", "https://upload.wikimedia.org.invalid/photo",
                               "https://user@upload.wikimedia.org/photo", "file:///photo", "https://upload.wikimedia.org:444/photo"})
            photos.show(QString("photo:") + url);
        QCOMPARE(network.sent.size(), 0);
        ready.clear();
        photos.show("wiki:Test bird");
        photos.show("wiki:Test bird");
        QTRY_COMPARE(ready.size(), 2);
        QCOMPARE(service.asked, QStringList({"/api/rest_v1/page/summary/Test_bird", "/photo"}));
        QCOMPARE(network.sent.first().url().host(), "en.wikipedia.org");
        QVERIFY(network.sent.last().rawHeader("User-Agent").startsWith("Almanac/"));
        QVERIFY(network.sent.last().rawHeader("User-Agent").endsWith(" (+https://github.com/baldurkilgannon/almanac)"));
        QCOMPARE(ready.first()[2].toString(), "https://en.wikipedia.org/wiki/Bird");
        const auto bytes = QByteArray::fromBase64(ready.first()[1].toByteArray().split(',').last());
        QCOMPARE(QImage::fromData(bytes).size(), QSize(640, 300));
        Photos again(dir.path(), &network);
        QSignalSpy cached(&again, &Photos::ready);
        again.show("wiki:Test bird");
        QCOMPARE(cached.size(), 1);
        QCOMPARE(network.sent.size(), 2);
        for (const auto key : {"wiki:No picture", "wiki:Bad link", "photo:https://static.inaturalist.org/redirect",
                               "photo:https://static.inaturalist.org/downgrade", "photo:https://static.inaturalist.org/invalid",
                               "photo:https://static.inaturalist.org/large", "photo:https://static.inaturalist.org/other"}) {
            ready.clear();
            const auto before = network.sent.size();
            photos.show(key);
            QTRY_COMPARE(ready.size(), 1);
            QVERIFY(ready.first()[1].toString().isEmpty());
            photos.show(key);
            QCOMPARE(ready.size(), 2);
            QCOMPARE(network.sent.size(), before + 1);
        }
        QFile old(dir.filePath("old"));
        QVERIFY(old.open(QIODevice::WriteOnly));
        QVERIFY(old.resize(40000000));
        QVERIFY(old.setFileTime(QDateTime::currentDateTime().addDays(-1), QFileDevice::FileModificationTime));
        old.close();
        ready.clear();
        photos.show("photo:https://inaturalist-open-data.s3.amazonaws.com/safe");
        QTRY_COMPARE(ready.size(), 1);
        QVERIFY(!ready.first()[1].toString().isEmpty());
        QVERIFY(!old.exists());
    }

    void dictionaryHoldsTogether() {
        QQmlEngine engine;
        QQmlComponent component(&engine);
        component.setData("import QtQml\nimport 'qrc:/'\nimport 'qrc:/Tarot.js' as Tarot\nimport 'qrc:/Year.js' as Year\nQtObject {\n"
                          "id: root\nproperty Glossary g: Glossary {}\nproperty Cards c: Cards { dictionary: root.g }\n"
                          "function problems() { const bad = [], seen = {};\n"
                          "g.entries.forEach(e => { if (seen[e.key]) bad.push('twice ' + e.key); seen[e.key] = 1;\n"
                          "  if (!g.groups.some(x => x.key === e.group) || !e.name || !e.wiki || e.text.length < 20) bad.push(e.key) });\n"
                          "Year.upcoming(Date.now(), false, 500).concat(Year.upcoming(Date.now(), true, 500)).forEach(e => { if (!seen[e.key]) bad.push('no ' + e.key) });\n"
                          "Year.HOLIDAYS.concat(Year.SEASONS.map(s => ({ key: s }))).forEach(h => { if (!seen[h.key]) bad.push('no ' + h.key) });\n"
                          "Tarot.ids().forEach(id => { if (c.about(id).includes('undefined') || c.about(id).length < 40 || c.links(id).some(l => !l.name || !seen[l.key]) || Tarot.article(id).includes('undefined')) bad.push(id) });\n"
                          "return bad.join(', ') }\n"
                          "function links(id) { return c.links(id).map(l => l.name).join(' ') }\n"
                          "function link(title) { return g.link(title) } }", {});
        std::unique_ptr<QObject> words(component.create());
        QVERIFY2(words, qPrintable(component.errorString()));
        QVariant result;
        QMetaObject::invokeMethod(words.get(), "problems", Q_RETURN_ARG(QVariant, result));
        QCOMPARE(result.toString(), QString());
        const auto ask = [&](const char *function, const char *argument) {
            QMetaObject::invokeMethod(words.get(), function, Q_RETURN_ARG(QVariant, result), Q_ARG(QVariant, QString(argument)));
            return result.toString();
        };
        // As the Golden Dawn had them.
        QCOMPARE(ask("links", "pentacles-08"), QString("Pentacles Sun Virgo"));
        QCOMPARE(ask("links", "wands-02"), QString("Wands Mars Aries"));
        QCOMPARE(ask("links", "cups-10"), QString("Cups Mars Pisces"));
        QCOMPARE(ask("links", "swords-13"), QString("Swords Court cards Air"));
        QCOMPARE(ask("links", "major-11"), QString("Major arcana Libra"));
        QCOMPARE(ask("link", "All Saints' Day/x?y"), QString("https://en.wikipedia.org/wiki/All_Saints'_Day%2Fx%3Fy"));
    }
};

ALMANAC_PART("dictionary", DictionaryTests)
#include "dictionary_tests.moc"
