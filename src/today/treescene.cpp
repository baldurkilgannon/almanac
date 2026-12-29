#include "today/treescene.h"

#include <QHash>
#include <QPainter>
#include <QtMath>

#include <algorithm>
#include <cmath>
#include <vector>

namespace {

struct Tone {
    double r = 0, g = 0, b = 0;
    Tone() = default;
    Tone(double r, double g, double b) : r(r), g(g), b(b) {}
    Tone(int rgb) : r(rgb >> 16 & 255), g(rgb >> 8 & 255), b(rgb & 255) {}
    Tone operator*(double k) const { return {r * k, g * k, b * k}; }
    Tone operator*(const Tone &t) const { return {r * t.r, g * t.g, b * t.b}; }
    Tone operator+(const Tone &t) const { return {r + t.r, g + t.g, b + t.b}; }
};

double mix(double a, double b, double k) { return a + (b - a) * k; }
Tone mix(const Tone &a, const Tone &b, double k) { return a * (1 - k) + b * k; }
double step(double from, double to, double x) {
    const double t = qBound(0.0, (x - from) / (to - from), 1.0);
    return t * t * (3 - 2 * t);
}

// The same scatter every time, so the tree is always the same tree.
double chance(int x, int y, int seed) {
    quint32 h = quint32(x) * 374761393u + quint32(y) * 668265263u + quint32(seed) * 2246822519u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return ((h ^ (h >> 16)) & 0xffffff) / double(0x1000000);
}
double noise(double x, double y, int seed) {
    const int i = int(std::floor(x)), j = int(std::floor(y));
    const double u = step(0, 1, x - i), v = step(0, 1, y - j);
    return mix(mix(chance(i, j, seed), chance(i + 1, j, seed), u), mix(chance(i, j + 1, seed), chance(i + 1, j + 1, seed), u), v);
}
// The order in which an 8 by 8 patch fills up, 0 to 1.
double order(int x, int y) {
    int value = 0;
    for (int bit = 0; bit < 3; ++bit) {
        const int a = x >> bit & 1, b = y >> bit & 1;
        value |= ((a ^ b) << 1 | b) << (2 * (2 - bit));
    }
    return (value + 0.5) / 64;
}

// The middle of each month. Leaves run between two colors from branch to branch.
struct Season {
    double leaves, blossom, snow, litter, flowers;
    Tone leafA, leafB, grass, hills;
};
const Season YEAR[12] = {
    {0.00, 0.0, 0.92, 0.00, 0.00, 0x7a4a2c, 0x8a5a30, 0x7c7f6a, 0x8e9aa4}, // January
    {0.00, 0.0, 0.55, 0.00, 0.02, 0x8c5a48, 0x93684a, 0x7f7f62, 0x87908f},
    {0.16, 0.1, 0.05, 0.00, 0.16, 0x93a050, 0xa9704c, 0x80894f, 0x7f8a72},
    {0.72, 0.8, 0.00, 0.00, 0.30, 0x8fae4e, 0xa4b858, 0x74934a, 0x72895f},
    {0.95, 0.14, 0.00, 0.00, 0.50, 0x6f9c44, 0x8cb04e, 0x678f45, 0x628058},
    {1.00, 0.0, 0.00, 0.00, 0.42, 0x558340, 0x739a48, 0x6a8d45, 0x577553},
    {1.00, 0.0, 0.00, 0.00, 0.26, 0x4c783c, 0x688e44, 0x8b9450, 0x56724f},
    {0.98, 0.0, 0.00, 0.03, 0.14, 0x55753a, 0x758a42, 0xa4994f, 0x64744c},
    {0.92, 0.0, 0.00, 0.14, 0.08, 0x7d8a3c, 0xc09a3e, 0x9c954f, 0x7d7a4a},
    {0.80, 0.0, 0.00, 0.62, 0.02, 0xc9702c, 0xb0402c, 0x94894e, 0x93693f},
    {0.20, 0.0, 0.00, 0.95, 0.00, 0xa5602c, 0x8a4a2a, 0x857c50, 0x7e6a55},
    {0.02, 0.0, 0.48, 0.30, 0.00, 0x7f5230, 0x74482a, 0x7c7a5c, 0x828a8c},
};
Season at(double month) {
    const double from = std::fmod(month + 11.5, 12);
    const int i = int(from) % 12;
    const Season &a = YEAR[i], &b = YEAR[(i + 1) % 12];
    const double k = from - std::floor(from);
    return {mix(a.leaves, b.leaves, k), mix(a.blossom, b.blossom, k), mix(a.snow, b.snow, k), mix(a.litter, b.litter, k), mix(a.flowers, b.flowers, k),
            mix(a.leafA, b.leafA, k), mix(a.leafB, b.leafB, k), mix(a.grass, b.grass, k), mix(a.hills, b.hills, k)};
}

struct Tuft {
    double x, y, r, pick;
    // How much wider than high.
    double wide = 1.2;
};

enum Shape { Crown, Umbrella, Spire, Palm, Cactus };
enum Wood { Firs, Woods, Jungle, Scrub, Bare };

// A kind of tree. Its greens lie over the months' own by `own`; `fall` is what it turns.
struct Kind {
    Shape shape = Crown;
    Wood wood = Woods;
    bool evergreen = false;
    double own = 0;
    Tone greenA, greenB;
    Tone fallA = 0xc9702c, fallB = 0xb0402c;
    Tone bark = 0x6b5444;
    // Height and breadth beside an oak's, and how closed the crown is.
    double tall = 1, broad = 1, full = 1;
    // In flower: how much at most, when, for how long either side, and the color.
    double bloom = 0, when = 3.4, span = 0.9;
    Tone petal = 0xe8bcc0, petalLight = 0xf6e6dc;
    // What the ground is without rain.
    Tone dry = 0xa8985a;
};

const QHash<QString, Kind> &all() {
    static const QHash<QString, Kind> kinds = [] {
        QHash<QString, Kind> k;
        const Tone sand = 0xb99c72, red = 0xa9805a;
        const auto add = [&](const char *name, const Kind &base, const auto &change) { Kind one = base; change(one); k.insert(name, one); };
        const Kind leafy;
        Kind ever; ever.evergreen = true; ever.own = 1;
        add("whiteOak", leafy, [](Kind &t) { t.fallA = 0xa8562f, t.fallB = 0x8a3f33; });
        add("sugarMaple", leafy, [](Kind &t) { t.fallA = 0xd27a2c, t.fallB = 0xb83a2a, t.broad = 0.94; });
        add("englishOak", leafy, [](Kind &t) { t.fallA = 0xb98a3a, t.fallB = 0x96602c, t.broad = 1.06; });
        add("cherry", leafy, [](Kind &t) { t.bloom = 0.95, t.span = 0.8, t.fallA = 0xc06a3a, t.fallB = 0xa84a3c, t.bark = 0x5c4745; });
        add("elm", leafy, [](Kind &t) { t.fallA = 0xc7a13c, t.fallB = 0xa98336, t.wood = Scrub; });
        add("cottonwood", leafy, [](Kind &t) { t.fallA = 0xd9b23e, t.fallB = 0xc79434, t.wood = Scrub, t.bark = 0x7d6e5c, t.tall = 1.08; });
        add("aspen", leafy, [](Kind &t) { t.fallA = 0xe0b43a, t.fallB = 0xcf9230, t.wood = Firs, t.bark = 0xc9c6b4, t.broad = 0.55, t.tall = 1.12; });
        add("silverBirch", leafy, [](Kind &t) { t.fallA = 0xd8b244, t.fallB = 0xbf9238, t.wood = Firs, t.bark = 0xcfcdc2, t.broad = 0.62, t.tall = 1.1; });
        add("dwarfBirch", leafy, [](Kind &t) { t.fallA = 0xb8482c, t.fallB = 0x9a3a30, t.wood = Bare, t.tall = 0.34, t.broad = 1.5; });
        add("southernBeech", leafy, [](Kind &t) { t.fallA = 0xc75f2e, t.fallB = 0xa53a2c, t.broad = 0.85; });
        add("jacaranda", leafy, [](Kind &t) { t.bloom = 0.95, t.when = 4.6, t.span = 1.1, t.petal = 0x8a78b8, t.petalLight = 0xb9a8d8, t.fallA = 0xb09a48, t.fallB = 0x9c8a44; });
        add("mesquite", leafy, [&](Kind &t) { t.fallA = 0x9a9448, t.fallB = 0x8a8448, t.full = 0.62, t.tall = 0.72, t.broad = 1.25, t.wood = Scrub, t.dry = sand; });
        add("liveOak", ever, [](Kind &t) { t.greenA = 0x4c6a3c, t.greenB = 0x647e44, t.tall = 0.88, t.broad = 1.3; });
        add("coastLiveOak", ever, [](Kind &t) { t.greenA = 0x4f683c, t.greenB = 0x6a7c46, t.tall = 0.84, t.broad = 1.25, t.dry = 0xbfa566; });
        add("gum", ever, [&](Kind &t) { t.greenA = 0x66805c, t.greenB = 0x86966a, t.bark = 0xbfae98, t.full = 0.66, t.tall = 1.12, t.broad = 0.95, t.dry = red; });
        add("ohia", ever, [](Kind &t) { t.greenA = 0x4d6e48, t.greenB = 0x6c8a52, t.bloom = 0.2, t.when = 3, t.span = 9, t.petal = 0xb83a30, t.petalLight = 0xd8573c, t.wood = Jungle, t.broad = 0.8; });
        add("pohutukawa", ever, [](Kind &t) { t.greenA = 0x4f6c4a, t.greenB = 0x6d8558, t.bloom = 0.6, t.when = 5.7, t.span = 0.9, t.petal = 0xa82e2c, t.petalLight = 0xcf4a3a, t.tall = 0.86, t.broad = 1.25; });
        add("kapok", ever, [](Kind &t) { t.greenA = 0x3f7040, t.greenB = 0x5f8e48, t.bark = 0x93897a, t.tall = 1.2, t.broad = 1.05, t.wood = Jungle; });
        add("umbrellaThorn", ever, [&](Kind &t) { t.shape = Umbrella, t.greenA = 0x5f7a42, t.greenB = 0x7f9450, t.wood = Scrub, t.dry = 0xc0a35e; });
        add("stonePine", ever, [](Kind &t) { t.shape = Umbrella, t.greenA = 0x44683f, t.greenB = 0x5c7c48, t.bark = 0x86614a, t.tall = 1.15, t.broad = 0.8, t.dry = 0xb9a264; });
        add("whiteSpruce", ever, [](Kind &t) { t.shape = Spire, t.greenA = 0x47685a, t.greenB = 0x5d7d68, t.wood = Firs, t.broad = 0.8; });
        add("norwaySpruce", ever, [](Kind &t) { t.shape = Spire, t.greenA = 0x3f6248, t.greenB = 0x557552, t.wood = Firs; });
        add("douglasFir", ever, [](Kind &t) { t.shape = Spire, t.greenA = 0x3e6044, t.greenB = 0x567850, t.wood = Firs, t.tall = 1.12; });
        add("juniper", ever, [&](Kind &t) { t.greenA = 0x4f6a4c, t.greenB = 0x6e825c, t.bark = 0x7d6353, t.wood = Scrub, t.tall = 0.5, t.broad = 1.15, t.dry = 0xb8946a; });
        add("cabbagePalm", ever, [](Kind &t) { t.shape = Palm, t.greenA = 0x55783e, t.greenB = 0x769448, t.bark = 0x84715c, t.wood = Jungle, t.broad = 0.72; });
        add("coconutPalm", ever, [](Kind &t) { t.shape = Palm, t.greenA = 0x4f7c40, t.greenB = 0x7f9e4a, t.bark = 0x8f7a62, t.wood = Jungle; });
        add("datePalm", ever, [&](Kind &t) { t.shape = Palm, t.greenA = 0x667f56, t.greenB = 0x889868, t.bark = 0x7a5f48, t.wood = Scrub, t.broad = 0.85, t.dry = sand; });
        add("saguaro", ever, [&](Kind &t) { t.shape = Cactus, t.greenA = 0x4c6644, t.greenB = 0x5f7850, t.wood = Scrub, t.bloom = 1, t.when = 4.8, t.span = 0.8, t.dry = 0xb58d66; });
        return k;
    }();
    return kinds;
}
Kind kindOf(const QString &name) { return all().value(name, all()["whiteOak"]); }

// A month's figures made this kind's own.
Season seasonOf(const TreeScene::Moment &now, const Kind &kind) {
    Season s = at(now.month);
    double away = std::fabs(now.month - kind.when);
    away = std::min(away, 12 - away);
    s.blossom = kind.bloom * step(kind.span, kind.span * 0.35, away);
    if (kind.evergreen) {
        s.leaves = kind.full, s.litter = 0, s.leafA = kind.greenA, s.leafB = kind.greenB;
    } else {
        const double turned = now.month > 6 ? step(8.1, 9.7, now.month) : 1;
        s.leafA = mix(s.leafA, kind.fallA, now.month > 6 || now.month < 1 ? turned : 0), s.leafB = mix(s.leafB, kind.fallB, now.month > 6 || now.month < 1 ? turned : 0);
        // In flower before the leaves are out.
        s.leaves = std::max(s.leaves, 0.85 * s.blossom) * kind.full;
    }
    if (now.snow >= 0)
        s.snow = now.snow;
    if (now.lush >= 0) {
        // A mild winter leaves the ground greener than a cold one.
        s.grass = mix(kind.dry, mix(s.grass, Tone(0x6c8b48), 0.35), now.lush);
        s.hills = mix(mix(kind.dry, Tone(0x8a7a6c), 0.35), s.hills, now.lush);
        s.flowers *= 0.25 + 0.75 * now.lush;
    }
    return s;
}

class Painting {
public:
    Painting(QSize size, const TreeScene::Moment &moment)
        : w(size.width()), h(size.height()), now(moment), kind(kindOf(moment.tree)), year(seasonOf(moment, kind)), color(size_t(w) * h), near(size_t(w) * h, 0),
          day(step(-7, 5, moment.sun)), dusk(step(-10, -2, moment.sun) * (1 - step(0, 11, moment.sun)) * (1 - 0.85 * moment.cloud * moment.cloud)) {
        const double moonlight = (1 - moment.cloud) * step(0, 20, moment.moon) * (0.5 - 0.5 * std::cos(2 * M_PI * moment.phase));
        cast = mix(Tone(0.42, 0.48, 0.6) * (1 + 0.35 * moonlight), Tone(1, 1, 1), day);
        cast = mix(cast, Tone(0.98, 0.74, 0.66) * mix(0.62, 1, day), dusk * 0.8);
        // Under cloud the light is flat and a little blue.
        cast = cast * mix(Tone(1, 1, 1), Tone(0.84, 0.88, 0.92), moment.cloud * moment.cloud * day) * (1 - 0.3 * moment.gloom * day);
    }

    QImage paint() {
        sky();
        hills();
        ground();
        tree();
        QImage image(w, h, QImage::Format_ARGB32_Premultiplied);
        for (int y = 0; y < h; ++y) {
            auto *line = reinterpret_cast<QRgb *>(image.scanLine(y));
            for (int x = 0; x < w; ++x) {
                const double across = (x + 0.5) / w;
                // The tree holds on longer than the land behind it.
                const double there = near[y * w + x] ? step(0.0, 0.3, across) : step(0.1, 0.78, across);
                const Tone &c = color[y * w + x];
                line[x] = there > order(x, y) ? qPremultiply(qRgba(qBound(0, int(c.r), 255), qBound(0, int(c.g), 255), qBound(0, int(c.b), 255), near[y * w + x] ? 255 : LAND)) : 0;
            }
        }
        return image;
    }

private:
    // How solid the land and the sky are; the tree is all there.
    static constexpr int LAND = 160;

    // Fog thickens with distance, and lies low.
    Tone misty(const Tone &tone, double y, double far) const {
        return now.fog <= 0 ? tone : mix(tone, air(1), qBound(0.0, now.fog * (far + (1 - far) * 0.5 * step(0.35 * h, 0.85 * h, y)), 0.96));
    }

    void put(int x, int y, const Tone &tone, bool tree = false) {
        if (x < 0 || y < 0 || x >= w || y >= h)
            return;
        // As muted as the small pictures are.
        const double grey = tone.r * 0.3 + tone.g * 0.59 + tone.b * 0.11;
        color[y * w + x] = misty(mix(tone, Tone(grey, grey, grey), 0.2) * cast, y, 0.14);
        near[y * w + x] = near[y * w + x] || tree;
    }

    Tone air(double t) const {
        const double warm = 0.5 - 0.5 * std::cos(2 * M_PI * (now.month - 0.6) / 12);
        const Tone high = mix(mix(Tone(0x0b1124), Tone(0x141d38), warm), mix(Tone(0x7e97a8), Tone(0x5f93b0), warm), day);
        const Tone low = mix(Tone(0x2c4060), mix(Tone(0xd2d6d2), Tone(0xd8ddc6), warm), day);
        const Tone over = mix(mix(Tone(0x283246), Tone(0x8d979e), day), mix(Tone(0x46536a), Tone(0xc0c6c6), day), t) * (1 - 0.32 * now.gloom * day);
        const Tone c = mix(mix(high, low, std::pow(t, 1.3)), over, step(0.35, 1, now.cloud));
        const Tone red = t < 0.55 ? mix(Tone(0x3a4168), Tone(0xa0687a), t / 0.55) : mix(Tone(0xa0687a), Tone(0xeeb070), (t - 0.55) / 0.45);
        return mix(c, red, dusk * (0.25 + 0.65 * t));
    }

    void sky() {
        foot = 0.8 * h;
        const double mx = 0.8 * w, my = 0.12 * h, r = qMax(5.0, 0.052 * w);
        const double lit = step(-1, 5, now.moon) * (1 - 0.65 * day) * (1 - step(0.4, 0.95, now.cloud)) * (1 - 0.8 * now.fog);
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x) {
                const double grain = order(x, y) - 0.5, t = qBound(0.0, y / foot, 1.0);
                Tone c = air(qBound(0.0, std::round(t * 16 + grain) / 16, 1.0));
                const double cloud = noise(x / 38.0 + 3, y / 9.0, 5) * 0.6 + noise(x / 15.0, y / 5.0, 6) * 0.4;
                const double thick = std::round((step(0.78 - 0.55 * now.cloud, 1.0 - 0.42 * now.cloud, cloud) * mix(0.35 + 0.65 * t, 1, now.cloud) + grain * 0.12) * 4) / 4;
                c = mix(c, mix(air(1), mix(Tone(0xf4efe2), Tone(0x7c868e), qBound(0.0, now.cloud - 0.45 + now.gloom * 0.5, 1.0)), 0.55 * day), qBound(0.0, thick, 1.0) * mix(0.16, 0.6, day));
                if (chance(x, y, 11) < 0.0045 * (1 - t) && thick <= 0)
                    c = mix(c, Tone(0xe8e6d8), (1 - day) * (1 - 0.7 * dusk) * (0.35 + 0.65 * chance(x, y, 12)) * (1 - now.cloud) * (1 - now.fog));
                const double dx = (x + 0.5 - mx) / r, dy = (y + 0.5 - my) / r, d = dx * dx + dy * dy;
                if (lit > 0 && d < 9) {
                    if (d <= 1) {
                        // The edge of the light goes from one limb to the other through the month.
                        const double limb = std::sqrt(1 - dy * dy), side = now.south ? -dx : dx;
                        const double edge = std::cos(2 * M_PI * now.phase) * limb;
                        const bool on = now.phase < 0.5 ? side > edge : side < -edge;
                        const double sea = noise(dx * 2.4 + 7, dy * 2.4 + 3, 21) > 0.58 ? 0.86 : 1;
                        c = mix(c, on ? Tone(0xf0ead2) * sea : mix(c, Tone(0x56617a), 0.35), lit);
                    } else {
                        const double halo = (1 - std::sqrt(d) / 3) * 0.3 * (1 - std::abs(2 * now.phase - 1)) * lit * (1 - day);
                        c = mix(c, Tone(0xc9d2d8), qMax(0.0, std::round((halo + grain * 0.05) * 14) / 14));
                    }
                }
                color[y * w + x] = misty(c, y, 0.6);
            }
    }

    // Farther land takes more of the air's color.
    void hills() {
        const Tone haze = air(1);
        const auto land = [&](const Tone &tone, double far) { return mix(mix(tone * cast, haze, far), haze, now.fog * (0.45 + 0.5 * far)); };
        const auto fill = [&](int x, double from, const Tone &tone, int seed) {
            for (int y = qMax(0, int(from)); y < h; ++y)
                color[y * w + x] = tone * (noise(x / 3.0, y / 2.0, seed) > 0.62 ? 0.93 : 1);
        };
        const Tone snow(0xdfe5ea);
        for (int x = 0; x < w; ++x)
            fill(x, foot - h * (0.15 * noise(x / (w * 0.32) + 2, 0, 31) + 0.05 * noise(x / (w * 0.09), 0, 32) + 0.02),
                 land(mix(year.hills, snow, year.snow * 0.75), 0.68), 33);
        for (int x = 0; x < w; ++x)
            fill(x, foot - h * (0.09 * noise(x / (w * 0.24) + 9, 0, 34) + 0.025 * noise(x / (w * 0.07), 0, 35)),
                 land(mix(year.hills, snow, year.snow * 0.6), 0.44), 36);
        // What grows along the foot of the hills.
        const bool leafless = !kind.evergreen && kind.wood == Woods;
        const Tone fir = mix(Tone(0x32493c), Tone(0x40543c), qMin(1.0, year.leaves));
        const Tone round = leafless ? mix(Tone(0x6d6158), mix(year.leafA, year.leafB, 0.5) * 0.8, qMin(1.0, year.leaves * 1.2)) : kind.wood == Scrub ? mix(kind.dry * 0.62, Tone(0x66784c), 0.55) : mix(Tone(0x3f6440), Tone(0x557a46), 0.5);
        const auto dot = [&](int x, int y, const Tone &tone) {
            if (x >= 0 && x < w && y >= 0 && y < h)
                color[y * w + x] = land(tone, 0.24);
        };
        const double apart = kind.wood == Scrub ? 13 : 5;
        for (int i = 0; kind.wood != Bare && i * apart < w + 10; ++i) {
            const double cx = i * apart + (apart - 1) * chance(i, 0, 41), bottom = foot + 3;
            if (kind.wood == Firs) {
                const double tall = h * (0.035 + 0.045 * chance(i, 1, 41)) * (0.7 + 0.6 * noise(i / 5.0, 0, 42));
                for (int y = int(bottom - tall); y < bottom + h * 0.02; ++y) {
                    const double down = y - (bottom - tall), wide = qMin(5.0, down * 0.27 * (0.75 + 0.5 * (int(down) % 4) / 3.0));
                    for (int x = int(cx - wide); x <= cx + wide; ++x)
                        dot(x, y, chance(x, y, 43) < year.snow * 0.55 && int(down) % 4 > 1 ? snow : fir * (x < cx ? 1.12 : 0.86));
                }
                continue;
            }
            // Rounded crowns: a wood, taller in the jungle, and low bushes far apart in dry land.
            const double r = kind.wood == Scrub ? 2 + 3 * chance(i, 1, 41) : 5 + 4 * chance(i, 1, 41);
            const double cy = kind.wood == Scrub ? bottom - r * 0.4 : bottom - r * 0.4 - h * (kind.wood == Jungle ? 0.05 : 0.02) * noise(i / 4.0, 0, 42);
            const double tint = 0.86 + 0.28 * chance(i, 2, 41);
            for (int y = int(cy - r); y < bottom + (kind.wood == Scrub ? 1 : h * 0.02); ++y)
                for (int x = int(cx - r); x <= cx + r; ++x) {
                    const double dx = (x + 0.5 - cx) / r, dy = qMin(0.0, (y + 0.5 - cy) / r);
                    if (dx * dx + dy * dy > 0.75 + 0.35 * chance(x, y, 44) || (leafless && chance(x, y, 45) > 0.45 + year.leaves))
                        continue;
                    dot(x, y, chance(x, y, 43) < year.snow * 0.5 * (-dy) ? snow : round * tint * (1.02 - 0.16 * dx - 0.2 * dy - 0.12 * chance(x / 2, y / 2, 46)));
                }
        }
    }

    double rise(double x) const { return foot + h * 0.035 - h * 0.03 * std::exp(-std::pow((x / w - 0.66) / 0.32, 2)) + 1.6 * noise(x / 13.0, 0, 51); }

    void ground() {
        const Tone petals[] = {0xe9dfc4, 0xd9b04a, 0xb98bb4, 0xc9604e};
        for (int x = 0; x < w; ++x)
            for (int y = qMax(0, int(rise(x))); y < h; ++y) {
                const double deep = (y - rise(x)) / qMax(1.0, h - foot);
                // Blades stand, so the grain runs up and down.
                const double blade = noise(x * 0.9, y / 4.5, 52) + 0.5 * noise(x / 9.0, y / 5.0, 53);
                Tone c = year.grass * (std::round(mix(0.62, 1.22, blade / 1.5) * 9) / 9) * mix(1.06, 0.72, deep);
                const double drift = noise(x / 12.0, y / 4.0, 54) * 0.75 + chance(x, y, 55) * 0.25;
                if (drift < year.snow * 1.08)
                    c = mix(Tone(0xaebccb), Tone(0xf1f3f0), std::round(step(0.2, 0.8, noise(x / 10.0, y / 3.0, 56) + 0.15 * chance(x, y, 57)) * 4) / 4) * mix(1, 0.86, deep);
                // Leaves lie thickest under the crown.
                const double under = std::exp(-std::pow((x / double(w) - 0.66) / 0.34, 2));
                if (drift >= year.snow * 1.08 && chance(x / 2, y, 58) < year.litter * under * 0.6)
                    c = mix(year.leafA, year.leafB, chance(x / 2, y, 59)) * (0.75 + 0.45 * chance(x / 2, y, 60));
                // Bare ground between the tufts where it is dry.
                if (now.lush >= 0 && noise(x / 4.0, y / 1.6, 64) > 0.45 + 0.7 * now.lush && drift >= year.snow * 1.08)
                    c = kind.dry * (0.92 + 0.16 * chance(x, y, 65)) * mix(1.08, 0.82, deep);
                const double shade = std::pow((x / double(w) - 0.72) / 0.3, 2) + std::pow((y - rise(x) - h * 0.045) / (h * 0.028), 2);
                if (shade < 1 && chance(x, y, 61) > 0.25 * (1 - year.leaves))
                    c = c * mix(1, 0.72, day * (1 - 0.75 * now.cloud) * (0.35 + 0.65 * year.leaves));
                put(x, y, c);
            }
        for (int i = 0; i < w * 2; ++i) {
            const int x = int(chance(i, 0, 62) * w), y = int(rise(x) + 3 + chance(i, 1, 62) * (h - rise(x)));
            if (chance(i, 2, 62) > year.flowers * 0.55 * (0.4 + noise(x / 11.0, y / 8.0, 63)))
                continue;
            // Snowdrops and crocuses come first.
            const int kind = now.month < 2.2 ? 0 : now.month < 3.5 ? (i % 3 ? 2 : 1) : i % 4;
            put(x, y, petals[kind]);
            put(x + 1, y, petals[kind] * 0.86);
            put(x, y - 1, petals[kind] * 1.06);
            put(x, y + 1, year.grass * 0.62);
        }
    }

    // Birches and aspens are pale with dark scars across.
    Tone barkAt(int x, int y) const {
        if (kind.bark.r > 195 && noise(x / 3.5, y * 0.8, 75) > 0.7)
            return Tone(0x4a4440);
        return kind.bark;
    }

    void limb(double x, double y, double angle, double length, double thick, int depth, int id) {
        const int steps = qMax(2, int(length));
        for (int i = 0; i <= steps; ++i) {
            const double t = i / double(steps);
            const double bend = (noise(t * 3 + id * 7.3, 0, 71) - 0.5) * (depth ? 0.075 : 0.03);
            angle += bend;
            x += std::sin(angle) * length / steps;
            y -= std::cos(angle) * length / steps;
            double r = thick * mix(1, 0.72, t) / 2;
            if (!depth)
                r *= 1 + 0.75 * std::pow(1 - t, 7);
            for (int px = int(std::floor(x - r)); px <= int(x + r); ++px) {
                const double side = r > 0.6 ? (px + 0.5 - x) / r : 0;
                if (std::abs(side) > 1 && r > 0.6)
                    continue;
                const double bark = noise(px * 0.9, y / 6.0 + id, 72);
                const double lit = 0.95 - 0.42 * side + (bark - 0.5) * (r > 2 ? 0.6 : 0.2) - (depth > 3 ? 0.12 : 0);
                put(px, int(y), barkAt(px, int(y)) * (std::round(qBound(0.45, lit, 1.45) * 6) / 6), true);
                if (r > 1.2)
                    put(px, int(y) + 1, barkAt(px, int(y) + 1) * (std::round(qBound(0.45, lit - 0.05, 1.45) * 6) / 6), true);
            }
        }
        if (depth >= 3)
            tufts.push_back({x, y, size * (0.23 + 0.12 * chance(id, 1, 73)) * qBound(0.75, kind.broad, 1.1), chance(id, 2, 73)});
        if (depth >= 6 || length < 3)
            return;
        const int forks = depth == 0 ? 4 : depth < 3 && chance(id, 3, 73) > 0.45 ? 3 : 2;
        for (int k = 0; k < forks; ++k) {
            const double spread = forks > 1 ? k / double(forks - 1) - 0.5 : 0;
            double turn = angle + spread * (depth == 0 ? 1.9 : 1.15) * kind.broad + (chance(id, 4 + k, 73) - 0.5) * 0.4;
            // Branches reach out, then lift towards the light.
            turn = qBound(-1.75, turn * 0.94, 1.75);
            limb(x, y, turn, length * (depth == 0 ? 0.74 : 0.79) * (0.82 + 0.32 * chance(id, 9 + k, 73)), qMax(0.9, thick * (forks > 2 ? 0.56 : 0.64)), depth + 1, id * 4 + k + 1);
        }
    }

    // A straight piece of trunk or branch.
    void beam(double x1, double y1, double x2, double y2, double from, double to) {
        const int steps = qMax(1, int(std::hypot(x2 - x1, y2 - y1) * 1.5));
        for (int i = 0; i <= steps; ++i) {
            const double t = i / double(steps), x = mix(x1, x2, t), y = mix(y1, y2, t), r = mix(from, to, t) / 2;
            for (int px = int(std::floor(x - r)); px <= int(x + r); ++px) {
                const double side = r > 0.6 ? (px + 0.5 - x) / r : 0;
                if (std::abs(side) <= 1 || r <= 0.6)
                    put(px, int(y), barkAt(px, int(y)) * (std::round(qBound(0.45, 0.98 - 0.42 * side + (noise(px * 0.9, y / 6.0, 72) - 0.5) * 0.5, 1.45) * 6) / 6), true);
            }
        }
    }

    // Leaf color in shade and sun; shade leans to blue and light to yellow.
    static Tone lit(const Tone &leaf, double light) {
        const double tone = std::round(qBound(0.42, light, 1.6) * 5.5) / 5.5;
        return leaf * tone * mix(Tone(0.86, 0.96, 1.16), Tone(1.08, 1.03, 0.88), qBound(0.0, (tone - 0.42) / 1.1, 1.0));
    }

    // One flat roof of leaves, held up from below.
    void umbrella(double x, double y) {
        const double tall = size * 3.1 * kind.tall, reach = qMin(size * 1.75 * kind.broad, w * 0.52), split = y - tall * 0.52, roof = y - tall;
        beam(x, y, x + size * 0.08, split, size * 0.24, size * 0.16);
        for (int i = -3; i <= 3; ++i) {
            const double out = i / 3.0 + 0.12 * (chance(i, 0, 76) - 0.5), ex = x + out * reach * 0.82, ey = roof + size * (0.22 + 0.34 * out * out);
            const double mx = mix(x, ex, 0.52), my = mix(split, ey, 0.42);
            beam(x + size * 0.08, split, mx, my, size * 0.12, size * 0.08);
            beam(mx, my, ex, ey, size * 0.08, 1.6);
            beam(mx, my, mix(mx, ex, 0.3), ey, size * 0.06, 1.2);
        }
        for (int i = 0; i < 34; ++i) {
            const double out = 2 * chance(i, 1, 76) - 1;
            tufts.push_back({x + out * reach, roof + size * (0.12 + 0.34 * out * out + 0.24 * (chance(i, 2, 76) - 0.5)), size * (0.15 + 0.09 * chance(i, 3, 76)), chance(i, 4, 76), 2.5});
        }
    }

    // Boughs that hang a little, shorter towards the tip.
    void spire(double x, double y) {
        const double tall = qMin(size * 4.3 * kind.tall, y - h * 0.06), skirt = y - size * 0.34;
        beam(x, y, x, y - tall * 0.9, size * 0.2, 1.5);
        for (int py = int(y - tall); py < skirt; ++py) {
            const double down = (py - (y - tall)) / (skirt - (y - tall));
            for (int side = -1; side <= 1; side += 2) {
                // Boughs grow longer and farther apart downwards, and not alike on both sides.
                const double count = std::pow(down, 0.8) * 15 + (side > 0 ? 0.45 : 0) + 0.5 * noise(down * 9, side, 77);
                const int bough = int(count);
                const double within = count - bough, reach = 0.72 + 0.42 * chance(bough, side, 78);
                const double wide = size * 0.98 * kind.broad * std::pow(down, 0.86) * reach * (0.52 + 0.5 * within) + 1;
                for (int out = 0; out <= wide * 1.15; ++out) {
                    const int px = int(x) + side * out - (side < 0);
                    const double dx = out / wide;
                    if (dx > 0.72 + 0.5 * noise(px / 1.8, py / 1.6, 79))
                        continue;
                    // The bough droops, so towards its end it starts lower. The wood shows between.
                    const double hang = within - 0.34 * dx * dx + 0.18 * noise(px / 4.0, py / 3.0, 80);
                    if (hang < 0.12 && chance(px, py, 81) > 0.45)
                        continue;
                    const double light = 1.12 - 0.26 * side * dx - 0.62 * (1 - qMin(1.0, hang * 1.3)) + 0.16 * dx - 0.16 * down + 0.6 * (chance((px + py) / 2, py, 82) - 0.5);
                    const bool white = chance(px / 2, py, 74) < year.snow * 0.9 * step(0.3, 0.7, hang) * (1 - step(0.86, 1, within));
                    put(px, py, white ? Tone(0xe9eef0) * qBound(0.75, light, 1.04) : lit(mix(year.leafA, year.leafB, chance(px / 3, py / 2, 83)), light), true);
                }
            }
        }
    }

    void palm(double x, double y, double scale, int seed) {
        const double tall = size * 3.5 * kind.tall * scale, lean = size * 0.5 * (chance(seed, 0, 81) - 0.35) * scale, thick = size * 0.125 * scale / qMax(0.75, kind.broad);
        double cx = x, cy = y;
        for (int i = 0; i <= int(tall); ++i) {
            const double t = i / tall;
            cx = x + lean * t * t * 1.6, cy = y - i;
            const double r = thick / 2 * mix(1.15, 0.78, t) * (1 + 0.6 * std::pow(1 - t, 12));
            for (int px = int(std::floor(cx - r)); px <= int(cx + r); ++px) {
                const double side = (px + 0.5 - cx) / r;
                if (std::abs(side) <= 1) // Rings where old leaves sat.
                    put(px, int(cy), kind.bark * (std::round((1.02 - 0.4 * side - (i % 5 == 0 ? 0.26 : 0)) * 6) / 6), true);
            }
        }
        // Each leaf rises, bows over and hangs; the oldest, lowest ones are behind.
        const int fronds = 17;
        for (int i = 0; i < fronds; ++i) {
            const double young = i / double(fronds - 1), way = (i % 2 ? 1 : -1) * (0.35 + 0.65 * chance(i, seed, 82));
            const double length = size * (1.15 + 0.3 * chance(i, seed, 83)) * scale * mix(1, 0.85, young), out = way * mix(1.05, 0.55, young), up = mix(0.15, 1.35, young), fall = mix(0.95, 0.75, young);
            double before = -1;
            for (double t = 0.04; t <= 1; t += 0.45 / length) {
                const double fx = cx + out * length * (t - 0.12 * t * t), fy = cy - length * (up * t - fall * t * t);
                put(int(fx), int(fy), lit(year.leafB, 0.95), true);
                if (t * length - before < 2.1)
                    continue;
                before = t * length;
                // Leaflets hang from the rib on either side, the far ones shorter.
                const double leaf = length * 0.26 * std::sin(M_PI * qMin(1.0, t * 0.9 + 0.1)) * (0.75 + 0.5 * chance(int(t * length), i, 84));
                for (int half = 0; half < 2; ++half)
                    for (double d = 1; d < leaf * (half ? 0.6 : 1); d += 1) {
                        const double px = fx + (half ? -1 : 1) * (out > 0 ? 1 : -1) * d * 0.55, py = fy + d * (half ? 0.45 : 0.85);
                        put(int(px), int(py), lit(mix(year.leafA, year.leafB, young), 1.18 - 0.55 * d / leaf - 0.22 * way - 0.3 * (1 - young) - (half ? 0.15 : 0) + 0.2 * chance(int(t * length), i, 85)), true);
                    }
            }
        }
        // Nuts or dates under the leaves.
        for (int i = 0; i < 9; ++i)
            put(int(cx - 3 + 6 * chance(i, seed, 86)), int(cy + 2 + 4 * chance(i, seed, 87)), Tone(0x8a5f34) * (0.8 + 0.4 * chance(i, seed, 88)), true);
    }

    // Ribbed columns with round tops; an arm goes out, then up.
    void cactus(double x, double y) {
        const auto column = [&](double cx, double from, double to, double r) {
            for (int py = int(to); py < from; ++py) {
                const double cap = qMin(1.0, (py + 0.5 - to) / r), wide = r * std::sqrt(1 - (1 - cap) * (1 - cap));
                for (int px = int(std::floor(cx - wide)); px <= int(cx + wide); ++px) {
                    const double side = (px + 0.5 - cx) / r;
                    if (std::abs(px + 0.5 - cx) > wide)
                        continue;
                    // Ribs crowd towards the edges, with pale spines along them.
                    const double fold = std::asin(qBound(-1.0, side, 1.0)) * 3.4 + 20.5, groove = std::abs(fold - std::floor(fold) - 0.5) * 2;
                    Tone c = lit(mix(year.leafA, year.leafB, noise(px / 3.0, py / 7.0, 89)), 1.1 - 0.4 * side - 0.42 * groove + 0.2 * (chance(px, py, 90) - 0.5));
                    if (groove < 0.45 && chance(px, py / 2, 86) > 0.62)
                        c = Tone(0xb9ab84);
                    // Old wood at the foot.
                    if (py > y - size * 0.35 * chance(px, 0, 92))
                        c = mix(c, Tone(0x7d6a54), 0.6);
                    if (cap < 0.85 && chance(px, py, 87) < year.blossom * 0.7)
                        c = Tone(0xf2ead2);
                    if (cap < 0.7 && chance(px, py, 88) < year.snow)
                        c = Tone(0xe9eef0);
                    put(px, py, c, true);
                }
            }
        };
        const auto arm = [&](double side, double out, double at, double to, double r) {
            // An elbow: a quarter of a ring, up to where the column starts.
            const double turn = qMin(out, r * 2.6), cy = at - turn, ex = out - turn;
            for (int py = int(cy); py <= int(at + r); ++py)
                for (int px = 0; px <= int(out + r); ++px) {
                    const double dx = px - ex, dy = py - cy, away = px < ex ? py - at : std::hypot(dx, dy) - turn;
                    if (std::abs(away) > r)
                        continue;
                    const double groove = std::abs(std::fmod(away / r * 2 + 10.5, 1) - 0.5) * 2;
                    put(int(x + side * px), py, lit(mix(year.leafA, year.leafB, 0.5), 1.0 - 0.36 * away / r - 0.34 * groove + 0.2 * (chance(px, py, 90) - 0.5)), true);
                }
            column(x + side * out, cy + 1, to, r);
        };
        const double r = size * 0.17, tall = size * 3.5;
        arm(-1, size * 0.62, y - tall * 0.42, y - tall * 0.8, r * 0.74);
        arm(1, size * 0.56, y - tall * 0.54, y - tall * 0.9, r * 0.7);
        column(x, y, y - tall, r);
        arm(1, size * 0.36, y - tall * 0.3, y - tall * 0.46, r * 0.5);
    }

    void tree() {
        size = qMin(0.135 * h, 0.27 * w);
        const double x = 0.66 * w, y = rise(0.66 * w) + h * 0.03;
        if (kind.shape == Umbrella) umbrella(x, y);
        else if (kind.shape == Spire) spire(x, y);
        else if (kind.shape == Cactus) cactus(x, y);
        else if (kind.shape == Palm) {
            palm(x + size * 0.95, y - h * 0.015, 0.68, 2);
            palm(x - size * 0.1, y, 1, 1);
        } else {
            const double whole = size;
            size *= std::sqrt(kind.tall);
            limb(x, y, 0.04, size * 1.15 * std::sqrt(kind.tall), whole * 0.24 * qMin(1.0, kind.tall) * qBound(0.7, kind.broad, 1.1), 0, 1);
        }

        // Snow lies on whatever faces up.
        if (year.snow > 0.05 && (kind.shape == Crown || kind.shape == Umbrella))
            for (int row = h - 1; row > 0; --row)
                for (int col = 0; col < w; ++col)
                    if (near[row * w + col] && !near[(row - 1) * w + col] && row < rise(col) && noise(col / 3.0, row / 3.0, 74) < year.snow * 0.85)
                        put(col, row, Tone(0xe9eef0), true);

        // The low and shaded tufts first, the ones in the sun over them.
        double high = h, low = 0, left = w, right = 0;
        for (const Tuft &t : tufts) {
            high = qMin(high, t.y - t.r), low = qMax(low, t.y + t.r);
            left = qMin(left, t.x - t.r), right = qMax(right, t.x + t.r);
        }
        std::sort(tufts.begin(), tufts.end(), [](const Tuft &a, const Tuft &b) { return a.y + a.x * 0.35 > b.y + b.x * 0.35; });
        for (size_t i = 0; i < tufts.size(); ++i) {
            const Tuft &t = tufts[i];
            if (t.pick > year.leaves * 1.7)
                continue;
            const double open = 1.15 * (t.y - high) / qMax(1.0, low - high) + 0.35 * (t.x - left) / qMax(1.0, right - left);
            const double full = qBound(0.0, year.leaves * 1.05 - 0.25 * t.pick, 1.0);
            const Tone leaf = mix(year.leafA, year.leafB, t.pick);
            for (int py = int(t.y - t.r); py <= t.y + t.r; ++py)
                for (int px = int(t.x - t.r * t.wide); px <= t.x + t.r * t.wide; ++px) {
                    const double dx = (px + 0.5 - t.x) / (t.r * t.wide), dy = (py + 0.5 - t.y) / t.r;
                    const int seed = 80 + int(i % 7);
                    const double ragged = noise(px / 2.2, py / 2.2, seed);
                    if (dx * dx + dy * dy > 0.35 + 0.75 * ragged || chance(px / 2, py, seed + 8) > full)
                        continue;
                    // A leaf is two pixels wide, now and then turned to the light.
                    const double light = 1.12 - 0.34 * dx - 0.42 * dy - 0.42 * (open - 0.55) + 0.55 * (chance((px + py) / 2, py, seed + 16) - 0.5);
                    // On evergreens snow settles on the tops.
                    if (kind.evergreen && dy < 0.1 && chance(px / 2, py, seed + 32) < year.snow * 0.8 * (0.3 - dy)) {
                        put(px, py, Tone(0xe9eef0), true);
                        continue;
                    }
                    const double tone = std::round(qBound(0.42, light, 1.6) * 5.5) / 5.5;
                    if (chance((px + py) / 2, py, seed + 24) < year.blossom)
                        put(px, py, mix(kind.petal, kind.petalLight, qBound(0.0, tone - 0.55, 1.0)) * qBound(0.6, 0.45 + tone * 0.5, 1.03), true);
                    else
                        put(px, py, lit(leaf, light), true);
                }
        }
    }

    const int w, h;
    const TreeScene::Moment now;
    const Kind kind;
    const Season year;
    std::vector<Tone> color;
    std::vector<char> near;
    std::vector<Tuft> tufts;
    const double day, dusk;
    double foot = 0, size = 0;
    Tone cast;
};

} // namespace

TreeScene::TreeScene(QQuickItem *parent) : QQuickPaintedItem(parent) {
    connect(this, &TreeScene::changed, this, [this] { update(); });
}

QImage TreeScene::draw(QSize size, const Moment &moment) {
    if (size.width() < 8 || size.height() < 8)
        return {};
    return Painting(size, moment).paint();
}

QStringList TreeScene::kinds() {
    return all().keys();
}

void TreeScene::paint(QPainter *painter) {
    const int block = qMax(1, m_block);
    const QImage image = draw({qCeil(width() / block), qCeil(height() / block)}, {m_tree, m_month, m_lush, m_snow, m_cloud, m_gloom, m_fog, m_sun, m_moon, m_phase, m_south});
    if (image.isNull())
        return;
    painter->setRenderHint(QPainter::SmoothPixmapTransform, false);
    painter->drawImage(QRectF(0, 0, image.width() * block, image.height() * block), image);
}

Falling::Falling(QQuickItem *parent) : QQuickPaintedItem(parent) {
    connect(this, &Falling::changed, this, [this] { update(); });
}

void Falling::paint(QPainter *painter) {
    const int period = qMax(8, m_period), across = qCeil(width()) + qAbs(m_drift) * 3;
    const int count = int(across * double(period) / (m_snow ? 900 : 700) * qBound(0.0, m_amount, 1.0));
    painter->setPen(Qt::NoPen);
    for (int i = 0; i < count; ++i) {
        const int x = int(chance(i, 1, 91) * across) - qAbs(m_drift) * 2, y = int(chance(i, 2, 91) * period);
        QColor color = m_color;
        color.setAlphaF(color.alphaF() * (0.45 + 0.55 * chance(i, 3, 91)));
        painter->setBrush(color);
        const int length = m_snow ? 1 : 4 + int(4 * chance(i, 4, 91)), wide = m_snow && chance(i, 5, 91) > 0.7 ? 4 : 2;
        for (int k = -1; k * period < height() + period; ++k)
            for (int part = 0; part < length; ++part) {
                const double left = x + k * m_drift + part * 2.0 * m_drift / period, top = y + k * period + part * 2;
                // Thinner towards the left, as the land is.
                if (step(0.05, 0.7, left / qMax(1.0, width())) > chance(i, 6, 91))
                    painter->drawRect(QRectF(std::floor(left / 2) * 2, std::floor(top / 2) * 2, wide, m_snow ? wide : 2));
            }
    }
}
