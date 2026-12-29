// Decks and cards.

#include "support/desktop.h"

#include "app/backend.h"
#include "tarot/decks.h"

#include <QFile>
#include <QTemporaryDir>

class TarotTests : public QObject {
    Q_OBJECT

private slots:
    void decksDropWhatIsWrong() {
        QTemporaryDir dir;
        QVERIFY(makeDeck(dir.path() + "/good", R"({"schemaVersion":1,"name":"Good\nDeck","aspect":0.6,"back":"../x.jpg","colors":{"card":"red","line":"#abcdef"}})"));
        QVERIFY(makeDeck(dir.path() + "/Bad Name", R"({"schemaVersion":1})"));
        QVERIFY(makeDeck(dir.path() + "/newer", R"({"schemaVersion":2})"));
        QVERIFY(makeDeck(dir.path() + "/broken", "{"));
        const QVariantList decks = Decks::list({dir.path(), dir.path() + "/nowhere"});
        QCOMPARE(decks.size(), 1);
        const QVariantMap deck = decks.first().toMap();
        QCOMPARE(deck.value("name").toString(), QString("Good Deck"));
        QCOMPARE(deck.value("aspect").toDouble(), 0.6);
        QCOMPARE(deck.value("back").toString(), QString());
        QCOMPARE(deck.value("card").toString(), QString("#07090e"));
        QCOMPARE(deck.value("line").toString(), QString("#abcdef"));
        QCOMPARE(deck.value("cards").toStringList().size(), 78);
        QCOMPARE(deck.value("missing").toInt(), 0);
        QVERIFY(QFile::remove(dir.path() + "/good/cards/cups-03.jpg"));
        QCOMPARE(Decks::read(dir.path() + "/good").value("missing").toInt(), 1);
    }

    void ownDeckReplacesTheBundledOne() {
        QTemporaryDir dir;
        QVERIFY(makeDeck(dir.path() + "/a/same", R"({"schemaVersion":1,"name":"Bundled"})"));
        QVERIFY(makeDeck(dir.path() + "/b/same", R"({"schemaVersion":1,"name":"Mine"})"));
        const QVariantList decks = Decks::list({dir.path() + "/a", dir.path() + "/b"});
        QCOMPARE(decks.size(), 1);
        QCOMPARE(decks.first().toMap().value("name").toString(), QString("Mine"));
    }

    void decksCanWordCardsTheirOwnWay() {
        QTemporaryDir dir;
        QVERIFY(makeDeck(dir.path() + "/own", R"({"schemaVersion":1,"name":"Own","readings":{"major-00.up.text":" Mine. ","major-00.up.text.more":"x","../x":"y","cups-01.down.ask":7}})"));
        const QVariantMap readings = Decks::read(dir.path() + "/own").value("readings").toMap();
        QCOMPARE(readings.size(), 1);
        QCOMPARE(readings.value("major-00.up.text").toString(), QString("Mine."));
        Desktop desktop;
        Backend backend(desktop.paths());
        QCOMPARE(backend.cardTexts().value("major-00.name").toString(), QString("The Fool"));
        QVERIFY(!backend.cardTexts().contains("tab"));
    }
};

ALMANAC_PART("tarot", TarotTests)
#include "tarot_tests.moc"
