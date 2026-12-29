#include "rainmap/worldmap.h"

#include <QCache>
#include <QFile>
#include <QFontMetricsF>
#include <QImageReader>
#include <QPainter>
#include <QPainterPath>
#include <QSet>
#include <QtEndian>
#include <QtMath>
#include <cmath>
#include <utility>

namespace {

enum Layer { Land, Lake, River, State, Border, Road, Town };
constexpr int side = 1 << 20;

struct Shape {
    quint8 layer, kind, zoom; // zoom is ten times the first one it is shown at
    quint16 name;
    QRect bounds;
    QList<QList<QPoint>> rings;
};

struct World {
    QStringList names;
    QList<Shape> shapes;

    World() {
        QFile file(":/map/world.map");
        if (!file.open(QIODevice::ReadOnly))
            return;
        const QByteArray raw = qUncompress(file.readAll());
        const uchar *at = reinterpret_cast<const uchar *>(raw.constData()), *const end = at + raw.size();
        bool good = end - at >= 2;
        const auto number = [&](int bytes) -> quint32 {
            if (!good || end - at < bytes)
                return good = false, 0;
            quint32 n = 0;
            for (int i = 0; i < bytes; ++i)
                n |= quint32(*at++) << 8 * i;
            return n;
        };
        const auto step = [&]() -> int {
            quint32 n = 0;
            for (int shift = 0; shift < 35; shift += 7) {
                const quint32 part = number(1);
                n |= (part & 127) << shift;
                if (part < 128)
                    break;
            }
            return int(n >> 1) ^ -int(n & 1);
        };
        for (int left = int(number(2)); good && left > 0; --left) {
            const int length = int(number(1));
            if (end - at < length)
                good = false;
            else
                names << QString::fromUtf8(reinterpret_cast<const char *>(at), length), at += length;
        }
        while (good && at < end) {
            Shape shape;
            shape.layer = quint8(number(1)), shape.kind = quint8(number(1)), shape.zoom = quint8(number(1)), shape.name = quint16(number(2));
            const bool area = shape.layer == Land || shape.layer == Lake;
            QPoint low(side * 2, side * 2), high(-side, -side);
            while (const quint32 count = number(4)) {
                if (count > quint32(end - at))
                    good = false;
                if (!good)
                    break;
                QList<QPoint> ring;
                ring.reserve(count);
                QPoint point;
                for (quint32 i = 0; i < count; ++i) {
                    const int dx = step(), dy = step();
                    point += QPoint(dx, dy);
                    ring << point;
                    low = {qMin(low.x(), point.x()), qMin(low.y(), point.y())}, high = {qMax(high.x(), point.x()), qMax(high.y(), point.y())};
                }
                shape.rings << ring;
                if (!area)
                    break;
            }
            shape.bounds = QRect(low, high);
            if (good && !shape.rings.isEmpty() && shape.name < names.size())
                shapes << shape;
        }
    }
};

const World &world() {
    static const World once;
    return once;
}

// The order in which a 4 by 4 patch fills up, so the dots lie evenly.
constexpr int order[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};

QColor mix(const QColor &a, const QColor &b, double part) {
    return QColor::fromRgbF(float(a.redF() + (b.redF() - a.redF()) * part), float(a.greenF() + (b.greenF() - a.greenF()) * part),
                            float(a.blueF() + (b.blueF() - a.blueF()) * part));
}

struct Colors {
    QColor sea, land, river, state, border, road, minor;
    explicit Colors(const WorldMap::View &v) {
        if (v.kind == "metro") {
            sea = mix(v.background, QColor("#4a86b4"), v.light ? 0.28 : 0.22);
            land = mix(v.background, v.foreground, v.light ? 0.02 : 0.05);
            river = sea;
            state = mix(land, v.foreground, 0.2), border = mix(land, v.foreground, 0.5);
            road = mix(land, v.foreground, 0.45), minor = mix(land, v.foreground, 0.22);
        } else {
            sea = QColor(v.light ? "#7fa9c0" : "#1d3a4d"), river = QColor(v.light ? "#6d9cb8" : "#2f5a73");
            state = QColor(v.light ? "#8c8067" : "#8d8a78"), border = QColor(v.light ? "#5a4638" : "#d8cda8");
            road = QColor(v.light ? "#b0603c" : "#b98a5a"), minor = QColor(v.light ? "#b99a72" : "#6f6550");
        }
    }
};

// One 45 degree square of land cover and relief, smaller when far away.
const QImage &landSquare(int x, int y, bool near) {
    static QCache<int, QImage> kept(80000); // kilobytes
    static const QImage none;
    const int key = (x * 4 + y) * 2 + near;
    if (!kept.contains(key)) {
        QImageReader reader(QString(":/map/land-%1-%2.jpg").arg(x).arg(y));
        if (!near)
            reader.setScaledSize({338, 338});
        auto image = new QImage(reader.read().convertToFormat(QImage::Format_RGB32));
        kept.insert(key, image, qMax(1, int(image->sizeInBytes() / 1024)));
    }
    const QImage *image = kept.object(key);
    return image ? *image : none;
}

const QImage &square(const QString &file) {
    static QCache<QString, QImage> kept(120000);
    static const QImage none;
    if (!kept.contains(file)) {
        auto image = new QImage(QImage(file).convertToFormat(QImage::Format_ARGB32_Premultiplied));
        kept.insert(file, image, qMax(1, int(image->sizeInBytes() / 1024)));
    }
    const QImage *image = kept.object(file);
    return image ? *image : none;
}

// Calls back with every shape in view and how far to move it; the map goes round.
template <typename Use> void inView(const WorldMap::View &view, std::initializer_list<Layer> layers, Use use) {
    const double scale = view.scale();
    const QPointF corner = view.corner();
    const QRectF window(corner.x() / scale, corner.y() / scale, view.size.width() / scale, view.size.height() / scale);
    const int first = qFloor(window.left() / side), last = qFloor(window.right() / side);
    for (const Shape &shape : world().shapes) {
        if (shape.zoom > view.zoom * 10 + 5 || std::find(layers.begin(), layers.end(), Layer(shape.layer)) == layers.end())
            continue;
        for (int turn = first; turn <= last; ++turn) {
            const QRectF bounds = QRectF(shape.bounds).translated(double(turn) * side, 0).adjusted(-1, -1, 1, 1);
            if (bounds.intersects(window))
                use(shape, QPointF(double(turn) * side * scale - corner.x(), -corner.y()));
        }
    }
}

QPolygonF onScreen(const QList<QPoint> &ring, double scale, QPointF move, double least = 0.7) {
    QPolygonF out;
    out.reserve(ring.size());
    for (qsizetype i = 0; i < ring.size(); ++i) {
        const QPointF p(ring[i].x() * scale + move.x(), ring[i].y() * scale + move.y());
        if (out.isEmpty() || i == ring.size() - 1 || (p - out.last()).manhattanLength() >= least)
            out << p;
    }
    return out;
}

void fill(QPainter &p, const WorldMap::View &view, Layer layer) {
    const double scale = view.scale();
    inView(view, {layer}, [&](const Shape &shape, QPointF move) {
        if (shape.bounds.width() * scale < 0.6 && shape.bounds.height() * scale < 0.6)
            return;
        if (shape.rings.size() == 1) {
            p.drawPolygon(onScreen(shape.rings.first(), scale, move));
            return;
        }
        QPainterPath path;
        for (const auto &ring : shape.rings)
            path.addPolygon(onScreen(ring, scale, move));
        p.drawPath(path);
    });
}

// Lines of a metro map: every road goes along a coarse grid, straight or at an eighth
// turn, and roads that share a stretch share the line.
struct Metro {
    using Spot = std::pair<int, int>;
    double grid; // in steps of the map
    explicit Metro(const WorldMap::View &view) {
        // By whole zooms, so nothing jumps while the map is moved.
        grid = side / (256 * std::exp2(std::floor(view.zoom))) * 11;
    }
    Spot snap(QPointF p) const { return {qRound(p.x() / grid), qRound(p.y() / grid)}; }
};

void straighten(const QList<QPoint> &line, qsizetype a, qsizetype b, double allow, QList<QPoint> &out) {
    const QPointF from = line[a], along = QPointF(line[b]) - from;
    const double length = std::hypot(along.x(), along.y());
    double worst = 0;
    qsizetype at = a;
    for (qsizetype i = a + 1; i < b; ++i) {
        const QPointF d = QPointF(line[i]) - from;
        const double off = length > 0 ? std::abs(d.x() * along.y() - d.y() * along.x()) / length : std::hypot(d.x(), d.y());
        if (off > worst)
            worst = off, at = i;
    }
    if (worst > allow) {
        straighten(line, a, at, allow, out);
        straighten(line, at, b, allow, out);
    } else {
        out << line[b];
    }
}

} // namespace

double WorldMap::View::scale() const { return 256 * std::exp2(zoom) / block / side; }

QPointF WorldMap::View::corner() const {
    // On whole blocks, so the pattern doesn't swim.
    const QPointF middle = flat(latitude, longitude) * side * scale();
    return {std::floor(middle.x() - size.width() / 2.0), std::floor(middle.y() - size.height() / 2.0)};
}

WorldMap::WorldMap(QQuickItem *parent) : QQuickPaintedItem(parent) {
    setOpaquePainting(true);
    connect(this, &WorldMap::changed, this, [this] { update(); });
    connect(this, &WorldMap::rainChanged, this, [this] { update(); });
}

bool WorldMap::ready() { return !world().shapes.isEmpty(); }

QPointF WorldMap::flat(double latitude, double longitude) {
    return {(longitude + 180) / 360, (1 - std::asinh(std::tan(qDegreesToRadians(qBound(-85.0, latitude, 85.0)))) / M_PI) / 2};
}

QPointF WorldMap::place(double x, double y) {
    const double longitude = (x - std::floor(x)) * 360 - 180;
    return {longitude, qRadiansToDegrees(std::atan(std::sinh(M_PI * (1 - 2 * qBound(0.0, y, 1.0)))))};
}

QImage WorldMap::ground(const View &view) {
    const Colors colors(view);
    const int w = view.size.width(), h = view.size.height();
    QImage image(view.size, QImage::Format_RGB32);
    image.fill(colors.sea);
    if (w < 1 || h < 1)
        return image;
    const bool metro = view.kind == "metro", smooth = view.block == 1;
    if (metro) {
        QPainter p(&image);
        p.setRenderHint(QPainter::Antialiasing, smooth);
        p.setPen(Qt::NoPen);
        p.setBrush(colors.land);
        fill(p, view, Land);
        p.setBrush(colors.sea);
        fill(p, view, Lake);
        return image;
    }
    QImage mask(view.size, QImage::Format_Grayscale8);
    mask.fill(0);
    {
        QPainter p(&mask);
        p.setRenderHint(QPainter::Antialiasing, smooth);
        p.setPen(Qt::NoPen);
        p.setBrush(Qt::white);
        fill(p, view, Land);
        p.setBrush(Qt::black);
        fill(p, view, Lake);
    }
    const double scale = view.scale();
    const QPointF corner = view.corner();
    // Closer in than this, the full picture has more to show than the small one.
    const bool near = 256 * std::exp2(view.zoom) / view.block / 360 > 7;
    const bool blend = near && 256 * std::exp2(view.zoom) / view.block / 360 > 24;
    const double shade = view.light ? 1.06 : 0.6;
    const QRgb sea = colors.sea.rgb();
    const int coarse = smooth ? 1 : 18;
    QList<double> across(w);
    for (int x = 0; x < w; ++x) {
        const double turn = (corner.x() + x + 0.5) / scale / side;
        across[x] = (turn - std::floor(turn)) * 8;
    }
    for (int y = 0; y < h; ++y) {
        const auto *in = mask.constScanLine(y);
        auto *out = reinterpret_cast<QRgb *>(image.scanLine(y));
        const double down = (90 - place(0, (corner.y() + y + 0.5) / scale / side).y()) / 45;
        const int row = qBound(0, int(down), 3);
        int column = -1;
        const QImage *land = nullptr;
        const QRgb *line = nullptr;
        for (int x = 0; x < w; ++x) {
            if (!in[x])
                continue;
            const int here = qMin(7, int(across[x]));
            if (here != column) {
                column = here;
                land = &landSquare(column, row, near);
                line = land->isNull() ? nullptr : reinterpret_cast<const QRgb *>(land->constScanLine(qBound(0, int((down - row) * land->height()), land->height() - 1)));
            }
            if (!line)
                continue;
            QRgb c;
            if (blend) {
                // Between four of the picture's points; its edge counts for the next one.
                const double u = qBound(0.0, (across[x] - here) * land->width() - 0.5, land->width() - 1.001), v = qBound(0.0, (down - row) * land->height() - 0.5, land->height() - 1.001);
                const int a = int(u), b = int(v), s = int((u - a) * 256), t = int((v - b) * 256);
                const auto *one = reinterpret_cast<const QRgb *>(land->constScanLine(b)), *two = reinterpret_cast<const QRgb *>(land->constScanLine(b + 1));
                const auto part = [&](auto channel) {
                    return ((channel(one[a]) * (256 - s) + channel(one[a + 1]) * s) * (256 - t) + (channel(two[a]) * (256 - s) + channel(two[a + 1]) * s) * t) >> 16;
                };
                c = qRgb(part([](QRgb q) { return qRed(q); }), part([](QRgb q) { return qGreen(q); }), part([](QRgb q) { return qBlue(q); }));
            } else {
                c = line[qBound(0, int((across[x] - here) * land->width()), land->width() - 1)];
            }
            const int lift = coarse > 1 ? order[y % 4][x % 4] * coarse / 16 : 0;
            const auto tone = [&](int v) { return qBound(0, (int(v * shade) + lift) / coarse * coarse, 255); };
            const QRgb made = qRgb(tone(qRed(c)), tone(qGreen(c)), tone(qBlue(c)));
            const int part = in[x];
            out[x] = part == 255 ? made
                                 : qRgb((qRed(made) * part + qRed(sea) * (255 - part)) / 255, (qGreen(made) * part + qGreen(sea) * (255 - part)) / 255,
                                        (qBlue(made) * part + qBlue(sea) * (255 - part)) / 255);
        }
    }
    return image;
}

QImage WorldMap::lines(const View &view) {
    const Colors colors(view);
    QImage image(view.size, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    if (image.isNull())
        return image;
    const double scale = view.scale();
    const bool metro = view.kind == "metro";
    QPainter p(&image);
    p.setRenderHint(QPainter::Antialiasing, view.block == 1);
    const double thin = view.block == 1 ? 1.3 : 1;
    const auto draw = [&](Layer layer, auto pen) {
        inView(view, {layer}, [&](const Shape &shape, QPointF move) {
            const QPen use = pen(shape);
            if (use.style() == Qt::NoPen)
                return;
            p.setPen(use);
            p.drawPolyline(onScreen(shape.rings.first(), scale, move));
        });
    };
    draw(River, [&](const Shape &shape) { return QPen(colors.river, shape.zoom <= 40 && view.zoom > 5 ? thin * 2 : thin); });
    draw(State, [&](const Shape &) { return QPen(colors.state, thin, Qt::DotLine); });
    draw(Border, [&](const Shape &shape) { return QPen(colors.border, thin, shape.kind ? Qt::DashLine : Qt::SolidLine); });
    if (!metro) {
        draw(Road, [&](const Shape &shape) {
            const bool main = shape.kind & 1;
            if (view.zoom < (main ? 5 : 6.5))
                return QPen(Qt::NoPen);
            return QPen(main ? colors.road : colors.minor, main && view.zoom >= 7 ? thin * 2 : thin);
        });
        return image;
    }

    // Each stretch of the grid once, with the route it was first given.
    const Metro grid(view);
    static const QList<QColor> palette{"#d8483e", "#2f7fc4", "#3f9d57", "#e0982c", "#8a5bb0", "#1fa0a0", "#d8689a", "#96703f"};
    struct Stretch { int x, y, dx, dy, color; bool main; };
    QHash<quint64, qsizetype> known;
    QList<Stretch> stretches;
    QList<QPoint> bent;
    inView(view, {Road}, [&](const Shape &shape, QPointF move) {
        const bool main = shape.kind & 1;
        if (view.zoom < (main ? 4 : 6.5) && shape.zoom > 30)
            return;
        const int turn = qRound((move.x() + view.corner().x()) / scale / side);
        const auto &line = shape.rings.first();
        bent.clear();
        bent << line.first();
        straighten(line, 0, line.size() - 1, grid.grid * 0.7, bent);
        const QString &route = world().names[shape.name];
        const int color = main ? (route.isEmpty() ? -1 : int(qHash(route, 7) % size_t(palette.size()))) : -1;
        auto at = grid.snap(bent.first());
        for (qsizetype i = 1; i < bent.size(); ++i) {
            const auto to = grid.snap(bent[i]);
            while (at != to) {
                const int dx = (to.first > at.first) - (to.first < at.first), dy = (to.second > at.second) - (to.second < at.second);
                // From the same end both ways, so that two directions are one stretch.
                const bool back = dx < 0 || (dx == 0 && dy < 0);
                const Stretch one{(back ? at.first + dx : at.first) + qRound(turn * (side / grid.grid)), back ? at.second + dy : at.second, back ? -dx : dx, back ? -dy : dy, color, main};
                const quint64 key = quint64(quint32(one.x)) << 34 ^ quint64(quint32(one.y)) << 4 ^ quint64((one.dx + 1) * 3 + one.dy + 1);
                if (const auto old = known.constFind(key); old == known.constEnd()) {
                    known.insert(key, stretches.size());
                    stretches << one;
                } else if (Stretch &was = stretches[old.value()]; (main && !was.main) || (was.color < 0 && color >= 0)) {
                    was.color = color, was.main = main;
                }
                at = {at.first + dx, at.second + dy};
            }
        }
    });
    // A few loose stretches of road make no line: leave out what isn't joined to more.
    QHash<QPair<int, int>, int> group;
    QList<int> parent;
    const auto root = [&](int i) {
        while (parent[i] != i)
            i = parent[i] = parent[parent[i]];
        return i;
    };
    const auto end = [&](int x, int y) {
        const auto found = group.constFind({x, y});
        if (found != group.constEnd())
            return found.value();
        parent << int(parent.size());
        group.insert({x, y}, int(parent.size()) - 1);
        return int(parent.size()) - 1;
    };
    for (const Stretch &one : std::as_const(stretches)) {
        if (!one.main)
            continue;
        const int a = root(end(one.x, one.y)), b = root(end(one.x + one.dx, one.y + one.dy));
        parent[a] = b;
    }
    QHash<int, int> many;
    for (const Stretch &one : std::as_const(stretches))
        if (one.main)
            ++many[root(end(one.x, one.y))];
    for (Stretch &one : stretches)
        if (one.main && many.value(root(end(one.x, one.y))) < 5)
            one.main = false, one.color = -1;

    const double step = grid.grid * scale;
    const QPointF corner = view.corner();
    for (const bool main : {false, true}) {
        for (const Stretch &one : stretches) {
            if (one.main != main)
                continue;
            QPen pen(one.color < 0 ? main ? colors.road : colors.minor : view.light ? palette[one.color] : palette[one.color].lighter(112),
                     main ? view.zoom < 6 ? 2 / double(view.block) * 1.2 : 4.4 / view.block : 1.6 / view.block);
            pen.setCapStyle(Qt::RoundCap);
            p.setPen(pen);
            const QPointF from(one.x * step - corner.x(), one.y * step - corner.y());
            p.drawLine(from, from + QPointF(one.dx * step, one.dy * step));
        }
    }
    return image;
}

QImage WorldMap::squares(const View &view, const QVariantList &rain, const QVariantList &beyond) {
    QImage image(view.size, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    if (image.isNull())
        return image;
    const double all = view.scale() * side;
    const QPointF corner = view.corner();
    const auto lay = [&](QImage &onto, const QVariantList &tiles) {
        QPainter p(&onto);
        p.setCompositionMode(QPainter::CompositionMode_Source);
        for (const QVariant &value : tiles) {
            const QVariantMap tile = value.toMap();
            const double wide = all / (1 << qBound(0, tile["z"].toInt(), 20));
            const QImage picture = square(tile["file"].toString());
            if (picture.isNull())
                continue;
            for (int turn = qFloor(corner.x() / all); turn <= qFloor((corner.x() + view.size.width()) / all); ++turn) {
                // From edge to edge in whole pixels, so there are no seams.
                const double left = tile["x"].toInt() * wide + turn * all - corner.x(), top = tile["y"].toInt() * wide - corner.y();
                const QRect target(QPoint(qRound(left), qRound(top)), QPoint(qRound(left + wide) - 1, qRound(top + wide) - 1));
                if (target.intersects(onto.rect()))
                    p.drawImage(target, picture);
            }
        }
    };
    if (!beyond.isEmpty()) {
        QImage blind = image;
        lay(blind, beyond);
        const QRgb dot = qPremultiply(QColor(view.foreground.red(), view.foreground.green(), view.foreground.blue(), 70).rgba());
        const int gap = view.block == 1 ? 6 : 4;
        for (int y = 0; y < image.height(); ++y) {
            const auto *in = reinterpret_cast<const QRgb *>(blind.constScanLine(y));
            auto *out = reinterpret_cast<QRgb *>(image.scanLine(y));
            // Slanted lines that stay with the map.
            const qint64 row = qint64(corner.y()) + y;
            for (int x = 0; x < image.width(); ++x)
                if (qAlpha(in[x]) > 127 && (qint64(corner.x()) + x + row) % (gap * 2) == 0)
                    out[x] = dot;
        }
    }
    QImage wet(view.size, QImage::Format_ARGB32_Premultiplied);
    wet.fill(Qt::transparent);
    lay(wet, rain);
    QPainter p(&image);
    p.setOpacity(0.82);
    p.drawImage(0, 0, wet);
    return image;
}

WorldMap::View WorldMap::view() const {
    View v;
    v.kind = m_kind, v.latitude = m_latitude, v.longitude = m_longitude, v.zoom = m_zoom, v.light = m_light;
    v.background = m_background, v.foreground = m_foreground;
    v.block = qMax(1, m_block);
    v.size = QSize(qCeil(width() / v.block), qCeil(height() / v.block));
    return v;
}

void WorldMap::names(QPainter *painter, const View &view) const {
    const bool metro = view.kind == "metro";
    const Metro grid(view);
    const double scale = view.scale() * view.block;
    const QPointF corner = view.corner() * view.block;
    const QColor halo = metro ? mix(view.background, view.foreground, 0.03) : view.light ? QColor("#f4efdf") : QColor("#10181c");
    const QColor ink = metro ? view.foreground : view.light ? QColor("#2a2118") : QColor("#f4ecd6");
    QList<QRectF> taken;
    painter->setRenderHint(QPainter::Antialiasing, view.block == 1);
    const auto label = [&](QPointF at, const QString &name, int kind, bool own) {
        QFont font = painter->font();
        if (!m_font.isEmpty())
            font.setFamily(m_font);
        font.setPixelSize(own ? 15 : kind ? 14 : 12);
        font.setBold(own || kind == 2);
        const QFontMetricsF metrics(font);
        const double wide = metrics.horizontalAdvance(name), high = metrics.height();
        for (const bool right : {true, false}) {
            const QRectF box(right ? at.x() + 8 : at.x() - 8 - wide, at.y() - high / 2, wide, high);
            const QRectF room = box.united(QRectF(at.x() - 5, at.y() - 5, 10, 10)).adjusted(-3, -1, 3, 1);
            if (!own && std::any_of(taken.cbegin(), taken.cend(), [&](const QRectF &r) { return r.intersects(room); }))
                continue;
            taken << room;
            painter->setFont(font);
            const QPointF base(qRound(box.left()), qRound(box.top() + metrics.ascent()));
            painter->setPen(halo);
            for (const QPointF off : {QPointF(-1, -1), QPointF(0, -1), QPointF(1, -1), QPointF(-1, 0), QPointF(1, 0), QPointF(-1, 1), QPointF(0, 1), QPointF(1, 1)})
                painter->drawText(base + off, name);
            painter->setPen(ink);
            painter->drawText(base, name);
            const double r = own ? 5 : metro ? kind ? 4.5 : 3.5 : kind ? 3 : 2;
            painter->setPen(QPen(own ? QColor("#16242a") : metro ? ink : halo, metro && !own ? 1.6 : 1.5));
            painter->setBrush(own ? QColor("#ffcf8b") : metro ? halo : ink);
            const QRectF dot(at.x() - r, at.y() - r, r * 2, r * 2);
            if (view.block > 1 && !metro)
                painter->drawRect(dot);
            else
                painter->drawEllipse(dot);
            return;
        }
    };
    QPointF home(-1e9, -1e9);
    if (m_town.contains("latitude")) {
        const QPointF spot = flat(m_town["latitude"].toDouble(), m_town["longitude"].toDouble()) * side * scale;
        const double all = side * scale;
        home = spot - corner;
        home.setX(home.x() - std::floor(home.x() / all) * all);
        label(home, m_town["name"].toString(), 1, true);
    }
    const double least = view.zoom < 4 ? 1 : 0; // far out only the larger ones
    inView(view, {Town}, [&](const Shape &shape, QPointF move) {
        if (shape.kind < least)
            return;
        QPointF p = shape.rings.first().first();
        const QString &name = world().names[shape.name];
        if (metro) {
            const auto spot = grid.snap(p);
            p = QPointF(spot.first, spot.second) * grid.grid;
        }
        const QPointF at = p * scale + move * view.block;
        // The user's own town is there already.
        if (name == m_town["name"].toString() && (at - home).manhattanLength() < 40)
            return;
        label(at, name, shape.kind, false);
    });
}

void WorldMap::paint(QPainter *painter) {
    const View now = view();
    if (now.size.isEmpty())
        return;
    if (!(now == m_drawn) || m_ground.isNull()) {
        m_ground = ground(now);
        m_lines = lines(now);
        m_drawn = now;
    }
    QImage whole = m_ground;
    {
        QPainter p(&whole);
        p.drawImage(0, 0, squares(now, m_rain, m_beyond));
        p.drawImage(0, 0, m_lines);
    }
    painter->setRenderHint(QPainter::SmoothPixmapTransform, false);
    painter->drawImage(QRectF(0, 0, now.size.width() * now.block, now.size.height() * now.block), whole);
    names(painter, now);
}
