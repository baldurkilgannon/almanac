#include "fonts.h"

#include <QFontDatabase>

bool loadFonts() {
    bool loaded = true;
    for (const char *file : {":/fonts/Manaspace.ttf", ":/fonts/DepartureMono-Regular.otf"})
        loaded = QFontDatabase::addApplicationFont(file) != -1 && loaded;
    return loaded;
}
