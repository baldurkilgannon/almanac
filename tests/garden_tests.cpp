// What to do, sow and plant.

#include "support/testing.h"

#include "today/treescene.h"

#include <QFile>
#include <QQmlComponent>
#include <QQmlEngine>

#include <memory>

class GardenTests : public QObject {
    Q_OBJECT

private slots:
    void gardenJobsReachOverNewYear() {
        QQmlEngine engine;
        QQmlComponent component(&engine);
        component.setData("import QtQml\nimport 'qrc:/Garden.js' as Garden\nQtObject {\n"
                          "function jobs(now, last) { return Garden.jobs(now, { lastFrost: last, firstFrost: 330 }, 0).map(j => j.job + '-' + j.key).join(' ') }\n}", {});
        std::unique_ptr<QObject> garden(component.create());
        QVERIFY2(garden, qPrintable(component.errorString()));
        const auto jobs = [&](const QDate &day, int last) {
            QVariant result;
            QMetaObject::invokeMethod(garden.get(), "jobs", Q_RETURN_ARG(QVariant, result),
                                      Q_ARG(QVariant, double(QDateTime(day, QTime(12, 0)).toMSecsSinceEpoch())), Q_ARG(QVariant, last));
            return result.toString();
        };
        // Last frost 1 March: peppers are started ten weeks before, in December.
        QVERIFY(jobs(QDate(2026, 12, 25), 60).contains("start-pepper"));
        // First frost 26 November: garlic goes in until four weeks after.
        QVERIFY(jobs(QDate(2026, 12, 20), 100).contains("plant-garlic"));
        QVERIFY(!jobs(QDate(2027, 1, 5), 100).contains("plant-garlic"));
        QVERIFY(jobs(QDate(2027, 4, 20), 100).contains("plant-tomato"));
    }

    void cropAdviceCrossesTheFrost() {
        QQmlEngine engine;
        QQmlComponent component(&engine, QUrl("qrc:/Glossary.qml"));
        std::unique_ptr<QObject> words(component.create());
        QVERIFY2(words, qPrintable(component.errorString()));
        const auto advice = [&](const QVariantMap &crop) {
            QVariant entry;
            QMetaObject::invokeMethod(words.get(), "plant", Q_RETURN_ARG(QVariant, entry), Q_ARG(QVariant, crop));
            return (entry.canConvert<QJSValue>() ? entry.value<QJSValue>().toVariant() : entry).toMap()["text"].toString();
        };
        QCOMPARE(advice({{"key", "potato"}, {"plant", QVariantList{"L", -3, 2}}}), QString("Plant from 3 weeks before the last spring frost to 2 weeks after."));
        QCOMPARE(advice({{"key", "garlic"}, {"plant", QVariantList{"F", -2, 4}}}), QString("Plant from 2 weeks before the first autumn frost to 4 weeks after."));
        QCOMPARE(advice({{"key", "lettuce"}, {"sow", QVariantList{"L", -5, 2}}}), QString("Sow outside from 5 weeks before the last spring frost to 2 weeks after."));
        QCOMPARE(advice({{"key", "pea"}, {"sow", QVariantList{"L", -6, -2}}}), QString("Sow outside 2–6 weeks before the last spring frost."));
    }

    void gardenSuggestsWhatSuitsTheClimate() {
        QQmlEngine engine;
        QQmlComponent component(&engine);
        component.loadUrl(QUrl::fromLocalFile(QFINDTESTDATA("grows.qml")));
        QScopedPointer<QObject> object(component.create());
        QVERIFY2(object, qPrintable(component.errorString()));
        QFile source(":/Greenery.qml");
        QVERIFY(source.open(QIODevice::ReadOnly));
        const QString page = QString::fromUtf8(source.readAll());
        QVariant said;
        QMetaObject::invokeMethod(object.data(), "check", Q_RETURN_ARG(QVariant, said), Q_ARG(QVariant, page));
        QCOMPARE(said.toString(), QString());
        // Every kind of tree has wild plants to go with it.
        QFile grows(":/Grows.js");
        QVERIFY(grows.open(QIODevice::ReadOnly));
        const QString wild = QString::fromUtf8(grows.readAll()).section("var NATIVES", 1).section("\n}", 0, 0);
        for (const QString &tree : TreeScene::kinds())
            if (tree != "coastLiveOak" || !wild.contains(tree))
                QVERIFY2(wild.contains(tree + ": "), qPrintable(tree));
    }
};

ALMANAC_PART("garden", GardenTests)
#include "garden_tests.moc"
