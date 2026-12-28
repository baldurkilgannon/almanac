#pragma once

#include <QImage>
#include <QQuickPaintedItem>

// A tree on a hill as it is now: the leaves, blossom, snow and grass of the time of
// year, and the light of the hour. The land behind it thins out in a halftone
// towards the left, until only the page is there.
class TreeScene : public QQuickPaintedItem {
    Q_OBJECT
    // Through the year, 0 to 12 from the first of January, by the northern seasons.
    Q_PROPERTY(double month MEMBER m_month NOTIFY changed)
    // How high the sun stands, in degrees, and the moon with its phase (0.5 is full).
    Q_PROPERTY(double sun MEMBER m_sun NOTIFY changed)
    Q_PROPERTY(double moon MEMBER m_moon NOTIFY changed)
    Q_PROPERTY(double phase MEMBER m_phase NOTIFY changed)
    // Seen from the south the moon is lit from the other side.
    Q_PROPERTY(bool seenFromSouth MEMBER m_south NOTIFY changed)
    Q_PROPERTY(int block MEMBER m_block NOTIFY changed)

public:
    struct Moment {
        double month = 0, sun = 40, moon = -10, phase = 0.5;
        bool south = false;
    };

    explicit TreeScene(QQuickItem *parent = nullptr);
    void paint(QPainter *painter) override;
    static QImage draw(QSize size, const Moment &moment);

signals:
    void changed();

private:
    double m_month = 0, m_sun = 40, m_moon = -10, m_phase = 0.5;
    bool m_south = false;
    int m_block = 2;
};
