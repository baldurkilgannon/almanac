#pragma once

#include <QFileSystemWatcher>
#include <QList>
#include <QObject>
#include <QProcess>
#include <QStringList>
#include <QTimer>
#include <QVariantList>
#include <QVariantMap>

// What is installed, how it is set, and the tarot decks. Settings are the
// plugins' own, in Omarchy's shell.json: this reads that file and changes it
// only through `omarchy bar`, so the bar and this window always agree.
class Backend : public QObject {
    Q_OBJECT
    // By short name (tarot, horoscope, moon): installed, onBar, version,
    // settings (with defaults filled in), and supports (the keys it knows).
    Q_PROPERTY(QVariantMap plugins READ plugins NOTIFY changed)
    Q_PROPERTY(QVariantList decks READ decks NOTIFY changed)
    // The tarot cards' names and readings, see Decks::texts().
    Q_PROPERTY(QVariantMap cardTexts READ cardTexts NOTIFY changed)
    // The deck the bar shows: the one asked for, or the default without it.
    Q_PROPERTY(QString deck READ deck NOTIFY changed)
    Q_PROPERTY(QString decksFolder READ decksFolder CONSTANT)
    // What the last failed change said, empty after one that worked.
    Q_PROPERTY(QString problem READ problem NOTIFY problemChanged)

public:
    struct Paths {
        QString shellFile;
        QString plugins;
        QString decks;
        QString omarchy;
        QString opener;
    };
    static Paths userPaths();

    // Tests pass temp folders and a fake omarchy.
    explicit Backend(const Paths &paths = userPaths(), QObject *parent = nullptr);
    ~Backend() override;

    QVariantMap plugins() const { return m_plugins; }
    QVariantList decks() const { return m_decks; }
    QVariantMap cardTexts() const { return m_cardTexts; }
    QString deck() const;
    QString decksFolder() const { return m_paths.decks; }
    QString problem() const { return m_problem; }

    Q_INVOKABLE void set(const QString &plugin, const QString &key, const QVariant &value);
    Q_INVOKABLE void putOnBar(const QString &plugin);
    Q_INVOKABLE void openDecksFolder();
    Q_INVOKABLE void dismissProblem() { setProblem({}); }

signals:
    void changed();
    void problemChanged();

private:
    void reload();
    void watch();
    void run(const QStringList &arguments);
    void next();
    void finish(const QString &problem);
    void setProblem(const QString &problem);

    Paths m_paths;
    QVariantMap m_plugins;
    QVariantList m_decks;
    QVariantMap m_cardTexts;
    QString m_problem;
    QFileSystemWatcher m_watcher;
    QTimer m_debounce;
    QList<QStringList> m_queue;
    QProcess m_process;
    QTimer m_timeout;
};
