#pragma once

#include <QColor>
#include <QImage>
#include <QQuickPaintedItem>
#include <QVariantList>

// A map of the world that comes with Almanac (Natural Earth, made by tools/map-data.py),
// drawn as terrain, or as a metro map: main roads as lines at eighth turns, with the
// towns as their stations. The rain lies between the land and the names.
class WorldMap : public QQuickPaintedItem {
    Q_OBJECT
    // terrain or metro.
    Q_PROPERTY(QString kind MEMBER m_kind NOTIFY changed)
    // The middle, and how close: at 0 the world is 256 wide, and each step doubles that.
    Q_PROPERTY(double latitude MEMBER m_latitude NOTIFY changed)
    Q_PROPERTY(double longitude MEMBER m_longitude NOTIFY changed)
    Q_PROPERTY(double zoom MEMBER m_zoom NOTIFY changed)
    Q_PROPERTY(int block MEMBER m_block NOTIFY changed)
    Q_PROPERTY(bool light MEMBER m_light NOTIFY changed)
    Q_PROPERTY(QColor background MEMBER m_background NOTIFY changed)
    Q_PROPERTY(QColor foreground MEMBER m_foreground NOTIFY changed)
    Q_PROPERTY(QString fontFamily MEMBER m_font NOTIFY changed)
    // { name, latitude, longitude } of the user's town; empty for none.
    Q_PROPERTY(QVariantMap town MEMBER m_town NOTIFY changed)
    // Squares of rain, { file, z, x, y }, and of where no radar reaches.
    Q_PROPERTY(QVariantList rain MEMBER m_rain NOTIFY rainChanged)
    Q_PROPERTY(QVariantList beyond MEMBER m_beyond NOTIFY rainChanged)

public:
    struct View {
        QString kind = "terrain";
        double latitude = 0, longitude = 0, zoom = 3;
        QSize size;     // in blocks
        int block = 1;
        bool light = false;
        QColor background = QColor("#20282c"), foreground = QColor("#e8e6d8");
        // Pixels for each step of the map, and where its corner lies.
        double scale() const;
        QPointF corner() const;
        bool operator==(const View &) const = default;
    };

    explicit WorldMap(QQuickItem *parent = nullptr);
    void paint(QPainter *painter) override;
    static bool ready();
    static QImage ground(const View &view);
    static QImage lines(const View &view);
    static QImage squares(const View &view, const QVariantList &rain, const QVariantList &beyond);
    // Longitude and latitude to a square 1 wide, and back.
    static QPointF flat(double latitude, double longitude);
    Q_INVOKABLE static QPointF place(double x, double y);
    Q_INVOKABLE static QPointF spot(double latitude, double longitude) { return flat(latitude, longitude); }

signals:
    void changed();
    void rainChanged();

private:
    View view() const;
    void names(QPainter *painter, const View &view) const;
    QString m_kind = "terrain", m_font;
    double m_latitude = 20, m_longitude = 0, m_zoom = 3;
    int m_block = 2;
    bool m_light = false;
    QColor m_background = QColor("#20282c"), m_foreground = QColor("#e8e6d8");
    QVariantMap m_town;
    QVariantList m_rain, m_beyond;
    View m_drawn;
    QImage m_ground, m_lines;
};
