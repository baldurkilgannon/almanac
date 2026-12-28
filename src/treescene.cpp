#include "treescene.h"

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
};

class Painting {
public:
    Painting(QSize size, const TreeScene::Moment &moment)
        : w(size.width()), h(size.height()), now(moment), year(at(moment.month)), color(size_t(w) * h), near(size_t(w) * h, 0),
          day(step(-7, 5, moment.sun)), dusk(step(-10, -2, moment.sun) * (1 - step(0, 11, moment.sun))) {
        const double moonlight = step(0, 20, moment.moon) * (0.5 - 0.5 * std::cos(2 * M_PI * moment.phase));
        cast = mix(Tone(0.27, 0.33, 0.45) * (1 + 0.35 * moonlight), Tone(1, 1, 1), day);
        cast = mix(cast, Tone(0.98, 0.74, 0.66) * mix(0.62, 1, day), dusk * 0.8);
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
                line[x] = there > order(x, y) ? qRgb(qBound(0, int(c.r), 255), qBound(0, int(c.g), 255), qBound(0, int(c.b), 255)) : 0;
            }
        }
        return image;
    }

private:
    void put(int x, int y, const Tone &tone, bool tree = false) {
        if (x < 0 || y < 0 || x >= w || y >= h)
            return;
        // As muted as the small pictures are.
        const double grey = tone.r * 0.3 + tone.g * 0.59 + tone.b * 0.11;
        color[y * w + x] = mix(tone, Tone(grey, grey, grey), 0.2) * cast;
        near[y * w + x] = near[y * w + x] || tree;
    }

    Tone air(double t) const {
        const double warm = 0.5 - 0.5 * std::cos(2 * M_PI * (now.month - 0.6) / 12);
        const Tone high = mix(mix(Tone(0x0b1124), Tone(0x141d38), warm), mix(Tone(0x7e97a8), Tone(0x5f93b0), warm), day);
        const Tone low = mix(Tone(0x2c4060), mix(Tone(0xd2d6d2), Tone(0xd8ddc6), warm), day);
        const Tone c = mix(high, low, std::pow(t, 1.3));
        const Tone red = t < 0.55 ? mix(Tone(0x3a4168), Tone(0xa0687a), t / 0.55) : mix(Tone(0xa0687a), Tone(0xeeb070), (t - 0.55) / 0.45);
        return mix(c, red, dusk * (0.25 + 0.65 * t));
    }

    void sky() {
        foot = 0.8 * h;
        const double mx = 0.8 * w, my = 0.12 * h, r = qMax(5.0, 0.052 * w);
        const double lit = step(-1, 5, now.moon) * (1 - 0.65 * day);
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x) {
                const double grain = order(x, y) - 0.5, t = qBound(0.0, y / foot, 1.0);
                Tone c = air(qBound(0.0, std::round(t * 16 + grain) / 16, 1.0));
                const double cloud = noise(x / 38.0 + 3, y / 9.0, 5) * 0.6 + noise(x / 15.0, y / 5.0, 6) * 0.4;
                const double thick = std::round((step(0.56, 0.8, cloud) * (0.35 + 0.65 * t) + grain * 0.12) * 4) / 4;
                c = mix(c, mix(air(1), Tone(0xf4efe2), 0.55 * day), qBound(0.0, thick, 1.0) * mix(0.16, 0.6, day));
                if (chance(x, y, 11) < 0.0045 * (1 - t) && thick <= 0)
                    c = mix(c, Tone(0xe8e6d8), (1 - day) * (1 - 0.7 * dusk) * (0.35 + 0.65 * chance(x, y, 12)));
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
                color[y * w + x] = c;
            }
    }

    // Farther land takes more of the air's color.
    void hills() {
        const Tone haze = air(1);
        const auto land = [&](const Tone &tone, double far) { return mix(tone * cast, haze, far); };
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
        // A wood of firs along the foot of the hills.
        const Tone fir = mix(Tone(0x32493c), Tone(0x40543c), year.leaves);
        for (int i = 0; i * 5 < w + 10; ++i) {
            const double cx = i * 5 + 4 * chance(i, 0, 41), tall = h * (0.035 + 0.045 * chance(i, 1, 41)) * (0.7 + 0.6 * noise(i / 5.0, 0, 42));
            const double bottom = foot + 3;
            for (int y = int(bottom - tall); y < bottom + h * 0.02; ++y) {
                const double down = y - (bottom - tall), wide = qMin(5.0, down * 0.27 * (0.75 + 0.5 * (int(down) % 4) / 3.0));
                for (int x = int(cx - wide); x <= cx + wide; ++x)
                    if (x >= 0 && x < w && y >= 0 && y < h) {
                        const bool top = chance(x, y, 43) < year.snow * 0.55 && int(down) % 4 > 1;
                        color[y * w + x] = land(top ? snow : fir * (x < cx ? 1.12 : 0.86), 0.24);
                    }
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
                if (chance(x / 2, y, 58) < year.litter * under * 0.6)
                    c = mix(year.leafA, year.leafB, chance(x / 2, y, 59)) * (0.75 + 0.45 * chance(x / 2, y, 60));
                const double shade = std::pow((x / double(w) - 0.72) / 0.3, 2) + std::pow((y - rise(x) - h * 0.045) / (h * 0.028), 2);
                if (shade < 1 && chance(x, y, 61) > 0.25 * (1 - year.leaves))
                    c = c * mix(1, 0.72, day * (0.35 + 0.65 * year.leaves));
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
                put(px, int(y), Tone(0x6b5444) * (std::round(qBound(0.45, lit, 1.45) * 6) / 6), true);
                if (r > 1.2)
                    put(px, int(y) + 1, Tone(0x6b5444) * (std::round(qBound(0.45, lit - 0.05, 1.45) * 6) / 6), true);
            }
        }
        if (depth >= 3)
            tufts.push_back({x, y, size * (0.23 + 0.12 * chance(id, 1, 73)), chance(id, 2, 73)});
        if (depth >= 6 || length < 3)
            return;
        const int forks = depth == 0 ? 4 : depth < 3 && chance(id, 3, 73) > 0.45 ? 3 : 2;
        for (int k = 0; k < forks; ++k) {
            const double spread = forks > 1 ? k / double(forks - 1) - 0.5 : 0;
            double turn = angle + spread * (depth == 0 ? 1.9 : 1.15) + (chance(id, 4 + k, 73) - 0.5) * 0.4;
            // Branches reach out, then lift towards the light.
            turn = qBound(-1.75, turn * 0.94, 1.75);
            limb(x, y, turn, length * (depth == 0 ? 0.74 : 0.79) * (0.82 + 0.32 * chance(id, 9 + k, 73)), qMax(0.9, thick * (forks > 2 ? 0.56 : 0.64)), depth + 1, id * 4 + k + 1);
        }
    }

    void tree() {
        size = qMin(0.135 * h, 0.27 * w);
        const double x = 0.66 * w, y = rise(0.66 * w) + h * 0.03;
        limb(x, y, 0.04, size * 1.15, size * 0.24, 0, 1);

        // Snow lies on whatever faces up.
        if (year.snow > 0.05)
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
        const Tone petal(0xe8bcc0), petalLight(0xf6e6dc);
        for (size_t i = 0; i < tufts.size(); ++i) {
            const Tuft &t = tufts[i];
            if (t.pick > year.leaves * 1.7)
                continue;
            const double open = 1.15 * (t.y - high) / qMax(1.0, low - high) + 0.35 * (t.x - left) / qMax(1.0, right - left);
            const double full = qBound(0.0, year.leaves * 1.05 - 0.25 * t.pick, 1.0);
            const Tone leaf = mix(year.leafA, year.leafB, t.pick);
            for (int py = int(t.y - t.r); py <= t.y + t.r; ++py)
                for (int px = int(t.x - t.r * 1.2); px <= t.x + t.r * 1.2; ++px) {
                    const double dx = (px + 0.5 - t.x) / (t.r * 1.2), dy = (py + 0.5 - t.y) / t.r;
                    const int seed = 80 + int(i % 7);
                    const double ragged = noise(px / 2.2, py / 2.2, seed);
                    if (dx * dx + dy * dy > 0.35 + 0.75 * ragged || chance(px / 2, py, seed + 8) > full)
                        continue;
                    // A leaf is two pixels wide, now and then turned to the light.
                    const double lit = 1.12 - 0.34 * dx - 0.42 * dy - 0.42 * (open - 0.55) + 0.55 * (chance((px + py) / 2, py, seed + 16) - 0.5);
                    const double tone = std::round(qBound(0.42, lit, 1.6) * 5.5) / 5.5;
                    if (chance((px + py) / 2, py, seed + 24) < year.blossom)
                        put(px, py, mix(petal, petalLight, qBound(0.0, tone - 0.55, 1.0)) * qBound(0.6, 0.45 + tone * 0.5, 1.03), true);
                    else // Shade leans to blue and light to yellow.
                        put(px, py, leaf * tone * mix(Tone(0.86, 0.96, 1.16), Tone(1.08, 1.03, 0.88), qBound(0.0, (tone - 0.42) / 1.1, 1.0)), true);
                }
        }
    }

    const int w, h;
    const TreeScene::Moment now;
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

void TreeScene::paint(QPainter *painter) {
    const int block = qMax(1, m_block);
    const QImage image = draw({qCeil(width() / block), qCeil(height() / block)}, {m_month, m_sun, m_moon, m_phase, m_south});
    if (image.isNull())
        return;
    painter->setRenderHint(QPainter::SmoothPixmapTransform, false);
    painter->drawImage(QRectF(0, 0, image.width() * block, image.height() * block), image);
}
