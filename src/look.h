#pragma once

#include <QColor>
#include <QObject>
#include <QStringList>
#include <QTimer>
#include <QVariantList>
#include <QVariantMap>

class Theme;

// How this window looks, when it isn't simply the desktop's theme: another of
// Omarchy's themes, colors of the user's own over it, and the fonts. It is kept
// in Almanac's own settings; the desktop's theme is never touched.
class Look : public QObject {
    Q_OBJECT
    // Every installed theme by name: { slug, name, accent, background, foreground }.
    Q_PROPERTY(QVariantList themes READ themes NOTIFY themesChanged)
    // The one used here; empty follows the desktop.
    Q_PROPERTY(QString theme READ theme WRITE setTheme NOTIFY changed)
    // The user's own colors, by role: accent, background, foreground.
    Q_PROPERTY(QVariantMap own READ own NOTIFY changed)
    Q_PROPERTY(QString titleFont READ titleFont WRITE setTitleFont NOTIFY changed)
    Q_PROPERTY(QString textFont READ textFont WRITE setTextFont NOTIFY changed)
    // The sidebar shows only its pictures.
    Q_PROPERTY(bool narrow READ narrow WRITE setNarrow NOTIFY narrowChanged)
    Q_PROPERTY(QStringList titleFonts READ titleFonts CONSTANT)
    Q_PROPERTY(QStringList textFonts READ textFonts CONSTANT)

public:
    struct Paths {
        QString settings;
        QStringList themes;
    };
    static Paths userPaths();

    explicit Look(Theme *target, const Paths &paths = userPaths(), QObject *parent = nullptr);
    ~Look() override;

    QVariantList themes() const { return m_themes; }
    QString theme() const { return m_theme; }
    void setTheme(const QString &slug);
    QVariantMap own() const;
    QString titleFont() const { return m_titleFont; }
    void setTitleFont(const QString &family);
    QString textFont() const { return m_textFont; }
    void setTextFont(const QString &family);
    bool narrow() const { return m_narrow; }
    void setNarrow(bool narrow);
    // "monospace" is the desktop's own font.
    static QStringList titleFonts() { return {"Manaspace", "IM FELL English", "Atkinson Hyperlegible", "monospace"}; }
    static QStringList textFonts() { return {"Departure Mono", "Literata", "Atkinson Hyperlegible", "monospace"}; }

    // Reads the installed themes again.
    Q_INVOKABLE void refresh();
    Q_INVOKABLE void setColor(const QString &role, const QColor &color);
    Q_INVOKABLE void clearColor(const QString &role);
    // Back to the desktop's theme and the first fonts.
    Q_INVOKABLE void reset();

signals:
    void themesChanged();
    void narrowChanged();
    void changed();

private:
    void load();
    void save();
    void apply();
    QString folderOf(const QString &slug) const;

    Theme *m_target;
    Paths m_paths;
    QVariantList m_themes;
    QString m_theme;
    bool m_narrow = false;
    QHash<QString, QColor> m_own;
    QString m_titleFont = titleFonts().first();
    QString m_textFont = textFonts().first();
    // Dragging round the color wheel changes the color many times a second.
    QTimer m_saving;
};
