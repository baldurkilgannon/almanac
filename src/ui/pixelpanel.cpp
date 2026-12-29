#include "ui/pixelpanel.h"

#include <QImage>
#include <QPainter>
#include <QtMath>

PixelPanel::PixelPanel(QQuickItem *parent) : QQuickPaintedItem(parent) {
    connect(this, &PixelPanel::changed, this, [this] { update(); });
    connect(this, &PixelPanel::radiusChanged, this, [this] { update(); });
    connect(this, &PixelPanel::colorChanged, this, [this] { update(); });
}

QImage PixelPanel::picture() const {
    const int size = qMax(1, m_block), w = qCeil(width() / size), h = qCeil(height() / size);
    if (w < 1 || h < 1)
        return {};
    // The order in which a 4 by 4 patch fills up, so the dots lie evenly.
    static const int order[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};
    QImage image(w, h, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    const QRgb fill = qPremultiply(m_color.rgba()), glow = qPremultiply(m_glow.rgba());
    const QRgb edge = qPremultiply(m_edge.rgba()), lit = qPremultiply(m_edge.lighter(125).rgba()), shade = qPremultiply(m_edge.darker(135).rgba());
    const int notch = qMin(m_notch, qMin(w, h) / 2);
    const auto inside = [&](int x, int y) {
        if (x < 0 || y < 0 || x >= w || y >= h)
            return false;
        return qMin(x, w - 1 - x) + qMin(y, h - 1 - y) >= notch;
    };
    for (int y = 0; y < h; ++y) {
        const double low = m_reach > 0 ? 1 - (h - 1 - y) / (h * m_reach) : 0, dense = qBound(0.0, low, 1.0) * m_density * 16;
        auto *line = reinterpret_cast<QRgb *>(image.scanLine(y));
        for (int x = 0; x < w; ++x) {
            if (!inside(x, y))
                continue;
            line[x] = dense > order[y % 4][x % 4] + 0.5 ? glow : fill;
            if (m_edge.alpha() == 0)
                continue;
            const bool top = !inside(x, y - 1), bottom = !inside(x, y + 1);
            if (top || bottom || !inside(x - 1, y) || !inside(x + 1, y))
                line[x] = top ? lit : bottom ? shade : edge;
        }
    }
    return image;
}

void PixelPanel::paint(QPainter *painter) {
    if (m_style != "pixel") {
        const double radius = m_notch == 0 ? 0 : qMin(m_radius, qMin(width(), height()) / 2);
        painter->setRenderHint(QPainter::Antialiasing);
        painter->setPen(m_edge.alpha() ? QPen(m_edge, 1) : QPen(Qt::NoPen));
        painter->setBrush(m_color);
        const QRectF box = boundingRect().adjusted(0.5, 0.5, -0.5, -0.5);
        painter->drawRoundedRect(box, radius, radius);
        if (m_style == "paper" && m_edge.alpha() && width() >= 40 && height() >= 28) {
            painter->setBrush(Qt::NoBrush);
            painter->drawRect(box.adjusted(3, 3, -3, -3));
        }
        return;
    }
    const QImage image = picture();
    if (image.isNull())
        return;
    painter->setRenderHint(QPainter::SmoothPixmapTransform, false);
    painter->drawImage(QRectF(0, 0, image.width() * m_block, image.height() * m_block), image);
}
