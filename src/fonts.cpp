#include "fonts.h"

#include <QFontDatabase>

bool loadFonts() {
    bool loaded = true;
    for (const char *file : {":/fonts/Manaspace.ttf", ":/fonts/DepartureMono-Regular.otf", ":/fonts/Literata.ttf",
                             ":/fonts/IMFellEnglish-Regular.ttf", ":/fonts/AtkinsonHyperlegible-Regular.ttf",
                             ":/fonts/AtkinsonHyperlegible-Bold.ttf"})
        loaded = QFontDatabase::addApplicationFont(file) != -1 && loaded;
    return loaded;
}
