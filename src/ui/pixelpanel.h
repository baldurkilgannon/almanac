#pragma once

#include <QColor>
#include <QQuickPaintedItem>

// A box drawn in big pixels: stepped corners, an edge lit from above, and a
// halftone that thickens towards the bottom, from `color` to `glow`.
class PixelPanel : public QQuickPaintedItem {
    Q_OBJECT
    Q_PROPERTY(QColor color MEMBER m_color NOTIFY colorChanged)
    Q_PROPERTY(QColor glow MEMBER m_glow NOTIFY changed)
    Q_PROPERTY(QColor edge MEMBER m_edge NOTIFY changed)
    // How much of the box the halftone reaches up, 0 to 1, and how dense it gets.
    Q_PROPERTY(double reach MEMBER m_reach NOTIFY changed)
    Q_PROPERTY(double density MEMBER m_density NOTIFY changed)
    // Steps cut from each corner, and the size of a pixel.
    Q_PROPERTY(int notch MEMBER m_notch NOTIFY changed)
    Q_PROPERTY(int block MEMBER m_block NOTIFY changed)
    // Other than "pixel", a flat box with thin lines and round corners; "paper" has a double rule.
    Q_PROPERTY(QString style MEMBER m_style NOTIFY changed)
    Q_PROPERTY(double radius MEMBER m_radius NOTIFY radiusChanged)

public:
    explicit PixelPanel(QQuickItem *parent = nullptr);
    void paint(QPainter *painter) override;
    QImage picture() const;

signals:
    void colorChanged();
    void radiusChanged();
    void changed();

private:
    QColor m_color = Qt::transparent, m_glow = Qt::transparent, m_edge = Qt::transparent;
    double m_reach = 0.6, m_density = 0.55;
    int m_notch = 2, m_block = 2;
    QString m_style = "pixel";
    double m_radius = 0;
};
