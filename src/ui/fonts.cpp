#include "ui/fonts.h"

#include <QFont>
#include <QFontDatabase>
#include <QtQml>

#include "settings/look.h"
#include "ui/pixelpanel.h"
#include "today/treescene.h"
#include "rainmap/worldmap.h"

bool loadFonts() {
    qmlRegisterType<PixelPanel>("Pixel", 1, 0, "PixelPanel");
    qmlRegisterType<TreeScene>("Pixel", 1, 0, "TreeScene");
    qmlRegisterType<WorldMap>("Pixel", 1, 0, "WorldMap");
    qmlRegisterType<Falling>("Pixel", 1, 0, "Falling");
    bool loaded = true;
    for (const char *file : {":/fonts/Manaspace.ttf", ":/fonts/DepartureMono-Regular.otf", ":/fonts/Literata.ttf",
                             ":/fonts/IMFellEnglish-Regular.ttf", ":/fonts/AtkinsonHyperlegible-Regular.ttf",
                             ":/fonts/AtkinsonHyperlegible-Bold.ttf", ":/fonts/PixelifySans.ttf", ":/fonts/VT323.ttf",
                             ":/fonts/EBGaramond.ttf", ":/fonts/Inter.ttf", ":/fonts/Nunito.ttf", ":/fonts/Lexend.ttf",
                             ":/fonts/NotoSansSymbols-signs.ttf", ":/fonts/NotoSansSymbols2-sun.ttf"})
        loaded = QFontDatabase::addApplicationFont(file) != -1 && loaded;
    // None of the fonts to pick has the signs and planets, and some lack arrows.
    for (const QString &family : Look::titleFonts() + Look::textFonts())
        if (family != "monospace") // the desktop has its own fallbacks
            QFont::insertSubstitutions(family, {"Noto Sans Symbols", "Noto Sans Symbols 2"});
    return loaded;
}
