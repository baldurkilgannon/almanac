// The pictures and fonts.

#include "support/testing.h"

#include "settings/look.h"

#include <QFontDatabase>
#include <QImage>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QTextLayout>

#include <memory>

class UiTests : public QObject {
    Q_OBJECT

private slots:
    void everyPictureIsWhole() {
        QQmlEngine engine;
        QQmlComponent component(&engine);
        component.setData("import QtQml\nimport 'qrc:/'\nimport 'qrc:/Pixels.js' as Pixels\nQtObject {\n"
                          "id: root\nproperty Glossary g: Glossary {}\n"
                          "function problems() { const bad = [];\n"
                          "if (Pixels.NAMES.length !== new Set(Pixels.NAMES).size) bad.push('twice');\n"
                          "['sun', 'partly', 'cloud', 'fog', 'rain', 'snow', 'storm'].forEach(w => { if (!Pixels.NAMES.includes('weather_' + w)) bad.push(w) });\n"
                          "for (const c in Pixels.CLASSES) if (!Pixels.NAMES.includes(Pixels.CLASSES[c])) bad.push(c);\n"
                          "Pixels.KINDS.forEach(k => { if (!Pixels.NAMES.includes(k[0])) bad.push('kind ' + k[0]) });\n"
                          "g.entries.forEach(e => { if (e.icon && !Pixels.NAMES.includes(e.icon)) bad.push(e.key) });\n"
                          "return bad.join(', ') }\n"
                          "function rows() { return Math.ceil(Pixels.NAMES.length / 8) }\n"
                          "function kinds() { return [['Barn Owl', 'Aves'], ['American Crow', 'Aves'], ['White-crowned Sparrow', 'Aves'], ['House Sparrow', 'Aves'], ['Western Tiger Swallowtail', 'Insecta'], ['Coyote', 'Mammalia'], ['Hawk Moth', 'Insecta'], ['Sea Otter', 'Mammalia'], ['Common Raccoon', 'Mammalia']].map(a => Pixels.animal(a[0], a[1])).join(' ') } }", {});
        std::unique_ptr<QObject> pictures(component.create());
        QVERIFY2(pictures, qPrintable(component.errorString()));
        QVariant result;
        QMetaObject::invokeMethod(pictures.get(), "problems", Q_RETURN_ARG(QVariant, result));
        QCOMPARE(result.toString(), QString());
        QMetaObject::invokeMethod(pictures.get(), "kinds", Q_RETURN_ARG(QVariant, result));
        QCOMPARE(result.toString(), QString("owl crow sparrow sparrow butterfly coyote butterfly otter raccoon"));
        // A place on the sheet for every name.
        QMetaObject::invokeMethod(pictures.get(), "rows", Q_RETURN_ARG(QVariant, result));
        QCOMPARE(QImage(":/pixels.png").size(), QSize(512, 64 * result.toInt()));
    }

    void everyFontIsThere() {
        for (const auto &family : Look::titleFonts() + Look::textFonts() + QStringList{"Noto Sans Symbols", "Noto Sans Symbols 2"})
            if (family != "monospace")
                QVERIFY2(QFontDatabase::families().contains(family), qPrintable(family));
    }

    void signsAreDrawnInEveryFont() {
        const QString signs = QString::fromUtf8("♈♉♊♋♌♍♎♏♐♑♒♓☉☽☿♀♂♃♄♅♆♇←↑→↓−°ÆØÅæøå");
        for (const auto &family : Look::titleFonts() + Look::textFonts()) {
            // The desktop's font is the desktop's own affair; Title.qml gives Manaspace only what it has.
            if (family == "monospace" || family == "Manaspace")
                continue;
            QTextLayout layout(signs, QFont(family, 14));
            layout.beginLayout();
            layout.createLine();
            layout.endLayout();
            for (const auto &run : layout.glyphRuns())
                QVERIFY2(!run.glyphIndexes().contains(0), qPrintable(family + " leaves blanks, from " + run.rawFont().familyName()));
        }
    }
};

ALMANAC_PART("ui", UiTests)
#include "ui_tests.moc"
