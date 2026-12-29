#pragma once

#include <QColor>
#include <QFileSystemWatcher>
#include <QHash>
#include <QLocalSocket>
#include <QObject>
#include <QProcess>
#include <QTimer>
#include <QVariantMap>

// Follows the desktop live. On Omarchy that is its theme's whole palette; anywhere
// else the accent, window and text colors the desktop gives its apps. Hyprland's
// window rounding, where there is one, is the radius.
class Theme : public QObject {
    Q_OBJECT
    Q_PROPERTY(QColor accent READ accent NOTIFY changed)
    Q_PROPERTY(QColor accentForeground READ accentForeground NOTIFY changed)
    Q_PROPERTY(QColor background READ background NOTIFY changed)
    Q_PROPERTY(QColor foreground READ foreground NOTIFY changed)
    Q_PROPERTY(QVariantMap colors READ colors NOTIFY changed)
    Q_PROPERTY(bool light READ light NOTIFY changed)
    // How far the text stands out from the background, 1 to 21 (WCAG).
    Q_PROPERTY(double contrast READ contrast NOTIFY changed)
    // The desktop's own accent, background and foreground, whatever is used here.
    Q_PROPERTY(QVariantMap desktop READ desktop NOTIFY changed)
    Q_PROPERTY(int radius READ radius NOTIFY changed)

public:
    // Tests pass a temp directory, a fake hyprctl, and their own event socket.
    explicit Theme(const QString &currentDirectory = {}, QObject *parent = nullptr, const QString &hyprctl = {},
                   const QString &hyprlandEvents = {});
    ~Theme() override;

    QColor accent() const { return color("accent"); }
    QColor accentForeground() const;
    QColor background() const { return color("background"); }
    QColor foreground() const { return color("foreground"); }
    QVariantMap colors() const;
    bool light() const { return m_light; }
    int radius() const { return m_radius; }
    double contrast() const;
    QVariantMap desktop() const;

    // Shows another theme's colors.toml instead of the desktop's (empty for the
    // desktop's), with these colors over it: accent, background, foreground.
    void setLook(const QString &file, const QHash<QString, QColor> &own);

    struct Palette {
        QHash<QString, QColor> colors;
        bool light = false;
    };
    // A palette from the three colors every desktop has.
    static Palette from(QColor accent, const QColor &background, const QColor &foreground);
    static Palette readThemeColors(const QString &path);

signals:
    void changed();

private:
    QColor color(const QString &key) const;
    void reload();
    void refreshRounding();

    bool m_system = false;
    QString m_directory;
    QHash<QString, QColor> m_colors;
    QHash<QString, QColor> m_desktop;
    QString m_file;
    QHash<QString, QColor> m_own;
    bool m_light = false;
    QFileSystemWatcher m_watcher;
    QTimer m_debounce;
    QString m_hyprctl;
    int m_radius = 0;
    bool m_roundingAgain = false;
    QProcess m_roundingProcess;
    QTimer m_roundingTimeout;
    QLocalSocket m_events;
    QTimer m_reconnect;
};
