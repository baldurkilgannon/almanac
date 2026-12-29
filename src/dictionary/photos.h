#pragma once

#include "app/requests.h"

#include <QNetworkAccessManager>
#include <functional>

class Photos : public QObject {
    Q_OBJECT
public:
    explicit Photos(const QString &folder = cachePath(), QNetworkAccessManager *network = nullptr);
    static QString cachePath();
    Q_INVOKABLE void show(const QString &key);

signals:
    void ready(const QString &key, const QString &source, const QString &article);

private:
    using Done = std::function<void(const QString &, const QString &)>;
    void fetch(const QUrl &url, bool summary, Done done);
    void download(const QUrl &key, const QUrl &url, bool summary, int redirects);
    void finish(const QUrl &key, const QString &source = {}, const QString &article = {});
    QString path(const QUrl &key) const;
    void store(const QUrl &key, const QByteArray &data);

    QString m_folder;
    QNetworkAccessManager *m_network;
    QHash<QUrl, QList<Done>> m_pending;
    QHash<QUrl, Retry> m_retry;
};
