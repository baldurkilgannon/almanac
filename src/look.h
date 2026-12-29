#pragma once

#include <QColor>
#include <QObject>
#include <QStringList>
#include <QTimer>
#include <QVariantList>
#include <QVariantMap>

class Theme;

// How this window looks, when it isn't simply the desktop's theme: another of
// The themes to pick from, colors of the user's own over it, and the fonts. It is kept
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
    // How boxes, buttons and headings are drawn, apart from the colors: pixel,
    // plain, paper, soft, or desktop for the desktop's corners and font.
    Q_PROPERTY(QString style READ style WRITE setStyle NOTIFY changed)
    // pixel or line; empty goes with the style.
    Q_PROPERTY(QString pictures READ pictures WRITE setPictures NOTIFY changed)
    Q_PROPERTY(bool linePictures READ linePictures NOTIFY changed)
    // Everything in the window this many times as large.
    Q_PROPERTY(double zoom READ zoom WRITE setZoom NOTIFY changed)
    // Off hides those pages, and their words in the dictionary.
    Q_PROPERTY(bool tarot READ tarot WRITE setTarot NOTIFY contentsChanged)
    Q_PROPERTY(bool astrology READ astrology WRITE setAstrology NOTIFY contentsChanged)
    Q_PROPERTY(bool fishing READ fishing WRITE setFishing NOTIFY contentsChanged)
    Q_PROPERTY(bool hunting READ hunting WRITE setHunting NOTIFY contentsChanged)
    // How Today tells the year: calendar, wheel or both.
    Q_PROPERTY(QString year READ year WRITE setYear NOTIFY contentsChanged)
    // False until the first setup is done or skipped.
    Q_PROPERTY(bool started READ started WRITE setStarted NOTIFY startedChanged)
    // The sidebar shows only its pictures.
    Q_PROPERTY(bool alwaysPictures READ alwaysPictures WRITE setAlwaysPictures NOTIFY alwaysPicturesChanged)
    // The day, counted from 1970, whose card has been turned over.
    Q_PROPERTY(int turnedDay READ turnedDay WRITE setTurnedDay NOTIFY turnedDayChanged)
    // The rain map as terrain or metro.
    Q_PROPERTY(QString mapKind READ mapKind WRITE setMapKind NOTIFY mapKindChanged)
    Q_PROPERTY(bool skyDome READ skyDome WRITE setSkyDome NOTIFY skyDomeChanged)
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
    bool alwaysPictures() const { return m_alwaysPictures; }
    void setAlwaysPictures(bool enabled);
    bool skyDome() const { return m_skyDome; }
    void setSkyDome(bool dome);
    int turnedDay() const { return m_turnedDay; }
    void setTurnedDay(int day);
    QString mapKind() const { return m_mapKind; }
    void setMapKind(const QString &kind);
    // "monospace" is the desktop's own font.
    static QStringList titleFonts() {
        return {"Manaspace", "Pixelify Sans", "VT323", "IM FELL English", "EB Garamond", "Literata", "Inter", "Nunito",
                "Atkinson Hyperlegible", "Lexend", "monospace"};
    }
    static QStringList textFonts() {
        return {"Departure Mono", "Literata", "EB Garamond", "Inter", "Nunito", "Atkinson Hyperlegible", "Lexend", "monospace"};
    }
    // The text font that goes with a title font.
    Q_INVOKABLE static QString match(const QString &title);
    QString style() const { return m_style; }
    void setStyle(const QString &style);
    QString pictures() const { return m_pictures; }
    void setPictures(const QString &pictures);
    bool linePictures() const { return m_pictures.isEmpty() ? m_style != "pixel" : m_pictures == "line"; }
    double zoom() const { return m_zoom; }
    void setZoom(double zoom);
    bool tarot() const { return m_tarot; }
    void setTarot(bool on);
    bool astrology() const { return m_astrology; }
    void setAstrology(bool on);
    bool fishing() const { return m_fishing; }
    void setFishing(bool on);
    bool hunting() const { return m_hunting; }
    void setHunting(bool on);
    QString year() const { return m_year; }
    void setYear(const QString &year);
    bool started() const { return m_started; }
    void setStarted(bool started);
    // Whoever has a town from before there was a setup isn't new. Asked at each
    // start, but only counts while there are no settings at all.
    void meet(bool known);

    // Reads the installed themes again.
    Q_INVOKABLE void refresh();
    Q_INVOKABLE void setColor(const QString &role, const QColor &color);
    Q_INVOKABLE void clearColor(const QString &role);
    // Back to the desktop's theme and the first fonts.
    Q_INVOKABLE void reset();

signals:
    void themesChanged();
    void narrowChanged();
    void alwaysPicturesChanged();
    void skyDomeChanged();
    void mapKindChanged();
    void turnedDayChanged();
    void contentsChanged();
    void startedChanged();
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
    bool m_started = false;
    bool m_narrow = false;
    bool m_alwaysPictures = false;
    bool m_skyDome = true;
    int m_turnedDay = 0;
    QString m_mapKind = "terrain";
    bool m_tarot = true, m_astrology = true, m_fishing = true, m_hunting = true;
    QString m_style = "pixel", m_pictures, m_year = "calendar";
    double m_zoom = 1;
    QHash<QString, QColor> m_own;
    QString m_titleFont = titleFonts().first();
    QString m_textFont = textFonts().first();
    // Dragging round the color wheel changes the color many times a second.
    QTimer m_saving;
};
