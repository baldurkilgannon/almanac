// Runs the tests: all of them, or those named.
//     almanac_tests                      everything
//     almanac_tests weather sky          the parts in weather_tests.cpp and sky_tests.cpp
//     almanac_tests tidesAreReadRight    one test, from whichever part it is in
//     almanac_tests -functions           the names of all tests
// Qt Test's own options work as well. With -o results.txt,txt each part gets a file of
// its own, such as results-weather.txt.

#include "support/testing.h"

#include "ui/fonts.h"

#include <QFontDatabase>
#include <QQuickStyle>
#ifdef QT_WIDGETS_LIB
#include <QApplication>
#else
#include <QGuiApplication>
#endif

#include <cstdio>
#include <memory>

static QStringList testsOf(const QObject &part) {
    QStringList names;
    const auto *about = part.metaObject();
    for (int i = about->methodOffset(); i < about->methodCount(); ++i)
        if (const auto method = about->method(i); method.methodType() == QMetaMethod::Slot && method.access() == QMetaMethod::Private && method.parameterCount() == 0)
            names << QString::fromLatin1(method.name());
    return names;
}

int main(int argc, char **argv) {
#ifdef QT_WIDGETS_LIB
    QApplication app(argc, argv);
#else
    QGuiApplication app(argc, argv);
#endif
    app.setAttribute(Qt::AA_Use96Dpi, true);

    auto parts = Part::all();
    std::sort(parts.begin(), parts.end(), [](const Part &a, const Part &b) { return a.name < b.name; });
    QMap<QString, QStringList> tests;
    for (const Part &part : parts)
        tests[part.name] = testsOf(*std::unique_ptr<QObject>(part.make()));

    // What to run, and what is for Qt Test.
    QStringList options;
    QMap<QString, QStringList> chosen;
    const QStringList given = app.arguments().mid(1), withValue{"-o", "-eventdelay", "-keydelay", "-mousedelay", "-maxwarnings"};
    for (qsizetype i = 0; i < given.size(); ++i) {
        const QString &word = given[i];
        if (word == "-functions") {
            for (const QStringList &names : std::as_const(tests))
                for (const QString &name : names)
                    std::printf("%s()\n", qPrintable(name));
            return 0;
        }
        if (word.startsWith('-')) {
            options << word;
            if (withValue.contains(word) && i + 1 < given.size())
                options << given[++i];
            continue;
        }
        const QString test = QString(word).remove("()");
        bool found = tests.contains(word);
        if (found)
            chosen[word] = tests[word];
        for (auto it = tests.cbegin(); it != tests.cend() && !found; ++it)
            if (it->contains(test)) {
                chosen[it.key()] << test;
                found = true;
            }
        if (!found) {
            std::fprintf(stderr, "There is no test or part called %s\n", qPrintable(word));
            return 1;
        }
    }
    if (chosen.isEmpty())
        chosen = tests;

    QQuickStyle::setStyle("Material");
    if (!loadFonts() || !QFontDatabase::families().contains("Manaspace") || !QFontDatabase::families().contains("Departure Mono")) {
        std::fprintf(stderr, "The fonts did not load\n");
        return 1;
    }

    int failed = 0;
    for (const Part &part : std::as_const(parts)) {
        if (!chosen.contains(part.name))
            continue;
        QStringList words{app.arguments().first()};
        words += options;
        // Every file, but not "-", which is the terminal.
        for (qsizetype at = 1; at + 1 < words.size(); ++at)
            if (words[at] == "-o" && !words[++at].startsWith('-'))
                words[at].insert(QRegularExpression("(\\.\\w+)?(,\\w+)?$").match(words[at]).capturedStart(), "-" + part.name);
        words += chosen[part.name];
        const std::unique_ptr<QObject> tests(part.make());
        failed += QTest::qExec(tests.get(), words);
    }
    return qMin(failed, 127);
}
