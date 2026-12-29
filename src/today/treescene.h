#pragma once

#include <QImage>
#include <QQuickPaintedItem>

// A tree of the town's own kind in the land it grows in, as it is now: the leaves of
// the time of year, the light of the hour and the weather. The land behind it is
// half see-through, and thins out in a halftone towards the left.
class TreeScene : public QQuickPaintedItem {
    Q_OBJECT
    // One of kinds().
    Q_PROPERTY(QString tree MEMBER m_tree NOTIFY changed)
    // Through the year, 0 to 12 from the first of January, by the northern seasons.
    Q_PROPERTY(double month MEMBER m_month NOTIFY changed)
    // How green the ground is and how much snow lies, 0 to 1; below 0 goes by the month.
    Q_PROPERTY(double lush MEMBER m_lush NOTIFY changed)
    Q_PROPERTY(double snow MEMBER m_snow NOTIFY changed)
    // The sky, 0 to 1 each: how much of it is cloud, how dark the cloud is, and the fog.
    Q_PROPERTY(double cloud MEMBER m_cloud NOTIFY changed)
    Q_PROPERTY(double gloom MEMBER m_gloom NOTIFY changed)
    Q_PROPERTY(double fog MEMBER m_fog NOTIFY changed)
    // How high the sun stands, in degrees, and the moon with its phase (0.5 is full).
    Q_PROPERTY(double sun MEMBER m_sun NOTIFY changed)
    Q_PROPERTY(double moon MEMBER m_moon NOTIFY changed)
    Q_PROPERTY(double phase MEMBER m_phase NOTIFY changed)
    // Seen from the south the moon is lit from the other side.
    Q_PROPERTY(bool seenFromSouth MEMBER m_south NOTIFY changed)
    Q_PROPERTY(int block MEMBER m_block NOTIFY changed)

public:
    struct Moment {
        QString tree = "whiteOak";
        double month = 0, lush = -1, snow = -1, cloud = 0.25, gloom = 0, fog = 0, sun = 40, moon = -10, phase = 0.5;
        bool south = false;
    };

    explicit TreeScene(QQuickItem *parent = nullptr);
    void paint(QPainter *painter) override;
    static QImage draw(QSize size, const Moment &moment);
    static QStringList kinds();

signals:
    void changed();

private:
    QString m_tree = "whiteOak";
    double m_month = 0, m_lush = -1, m_snow = -1, m_cloud = 0.25, m_gloom = 0, m_fog = 0, m_sun = 40, m_moon = -10, m_phase = 0.5;
    bool m_south = false;
    int m_block = 2;
};

// Rain or snow in the air: painted once, and then only moved. It repeats every
// `period` down and `drift` across, so moving it by that much starts it over unseen.
class Falling : public QQuickPaintedItem {
    Q_OBJECT
    Q_PROPERTY(bool snow MEMBER m_snow NOTIFY changed)
    // 0 to 1.
    Q_PROPERTY(double amount MEMBER m_amount NOTIFY changed)
    Q_PROPERTY(int period MEMBER m_period NOTIFY changed)
    Q_PROPERTY(int drift MEMBER m_drift NOTIFY changed)
    Q_PROPERTY(QColor color MEMBER m_color NOTIFY changed)

public:
    explicit Falling(QQuickItem *parent = nullptr);
    void paint(QPainter *painter) override;

signals:
    void changed();

private:
    bool m_snow = false;
    double m_amount = 0.5;
    int m_period = 480, m_drift = 40;
    QColor m_color = Qt::white;
};
