#include "photos.h"

#include <QBuffer>
#include <QCryptographicHash>
#include <QDir>
#include <QImageReader>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>

namespace {
constexpr int limit = 3000000;

bool allowed(const QUrl &url, bool summary) {
    if (!url.isValid() || url.scheme() != "https" || url.port(443) != 443 || url.authority().contains('@'))
        return false;
    if (summary)
        return url.host() == "en.wikipedia.org" && url.path().startsWith("/api/rest_v1/page/summary/");
    return url.host() == "upload.wikimedia.org" || url.host() == "static.inaturalist.org"
        || url.host() == "inaturalist-open-data.s3.amazonaws.com";
}

// Only a small, freshly encoded raster reaches Quick.
QString picture(QByteArray data) {
    QBuffer buffer(&data);
    buffer.open(QIODevice::ReadOnly);
    QImageReader reader(&buffer);
    if (data.startsWith("\xff\xd8"))
        reader.setFormat("jpeg");
    else if (data.startsWith("\x89PNG"))
        reader.setFormat("png");
    else if (data.startsWith("RIFF") && data.mid(8, 4) == "WEBP")
        reader.setFormat("webp");
    else
        return {};
    reader.setAutoDetectImageFormat(false);
    const QSize size = reader.size();
    if (size.isEmpty() || size.width() > 4096 || size.height() > 4096 || size.width() * size.height() > 8000000)
        return {};
    if (size.width() > 640 || size.height() > 640)
        reader.setScaledSize(size.scaled(640, 640, Qt::KeepAspectRatio).expandedTo({1, 1}));
    reader.setAutoTransform(true);
    const auto image = reader.read();
    QBuffer output;
    output.open(QIODevice::WriteOnly);
    if (image.isNull() || !image.save(&output, "PNG"))
        return {};
    return "data:image/png;base64," + QString::fromLatin1(output.data().toBase64());
}

QPair<QString, QString> summaryLinks(const QByteArray &data) {
    const auto page = QJsonDocument::fromJson(data).object();
    QUrl photo(page["thumbnail"].toObject()["source"].toString(), QUrl::StrictMode);
    const QUrl article(page["content_urls"].toObject()["desktop"].toObject()["page"].toString(), QUrl::StrictMode);
    // Commons serves the same thumbnail path on upload. Never contact the alias.
    if (photo.authority() == "thumb.wikimedia.org" && photo.path().startsWith("/wikipedia/commons/thumb/"))
        photo.setHost("upload.wikimedia.org");
    photo.setQuery(QString());
    photo.setFragment({});
    if (!allowed(photo, false) || photo.host() != "upload.wikimedia.org" || !article.isValid() || article.scheme() != "https"
        || article.authority() != "en.wikipedia.org" || !article.path().startsWith("/wiki/"))
        return {};
    return {photo.toString(QUrl::FullyEncoded), article.toString(QUrl::FullyEncoded)};
}
}

QString Photos::cachePath() {
    return qEnvironmentVariable("XDG_CACHE_HOME", QDir::homePath() + "/.cache") + "/almanac/photos";
}

Photos::Photos(const QString &folder, QNetworkAccessManager *network)
    : m_folder(folder), m_network(network ? network : new QNetworkAccessManager(this)) {}

QString Photos::path(const QUrl &key) const {
    return m_folder + "/" + QCryptographicHash::hash(key.toEncoded(), QCryptographicHash::Sha256).toHex();
}

void Photos::store(const QUrl &key, const QByteArray &data) {
    QDir dir(m_folder);
    dir.mkpath(".");
    QSaveFile file(path(key));
    if (!file.open(QIODevice::WriteOnly) || file.write(data) != data.size() || !file.commit())
        return;
    qint64 total = 0;
    for (const auto &entry : dir.entryInfoList(QDir::Files, QDir::Time)) {
        total += entry.size();
        if (total > 40000000)
            dir.remove(entry.fileName());
    }
}

void Photos::show(const QString &key) {
    auto load = [this, key](const QString &url, const QString &article) {
        fetch(QUrl(url, QUrl::StrictMode), false, [this, key, article](const QString &source, const QString &) {
            emit ready(key, source, article);
        });
    };
    if (key.startsWith("wiki:")) {
        const auto title = QUrl::toPercentEncoding(key.mid(5).replace(' ', '_'));
        fetch(QUrl::fromEncoded("https://en.wikipedia.org/api/rest_v1/page/summary/" + title), true, load);
    } else if (key.startsWith("photo:")) {
        load(key.mid(6), {});
    }
}

void Photos::fetch(const QUrl &url, bool summary, Done done) {
    if (!allowed(url, summary) || !m_retry.value(url).ready())
        return done({}, {});
    auto &pending = m_pending[url];
    pending.append(done);
    if (pending.size() > 1)
        return;
    QFile file(path(url));
    if (file.open(QIODevice::ReadOnly) && file.size() <= limit) {
        const auto data = file.read(limit);
        const auto links = summary ? summaryLinks(data) : qMakePair(picture(data), QString());
        if (!links.first.isEmpty())
            return finish(url, links.first, links.second);
    }
    download(url, url, summary, 0);
}

void Photos::finish(const QUrl &key, const QString &source, const QString &article) {
    const auto pending = m_pending.take(key);
    for (const auto &done : pending)
        done(source, article);
}

void Photos::download(const QUrl &key, const QUrl &url, bool summary, int redirects) {
    QNetworkRequest request(url);
    request.setTransferTimeout(20000);
    request.setHeader(QNetworkRequest::UserAgentHeader, "Almanac/0.1");
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::ManualRedirectPolicy);
    request.setAttribute(QNetworkRequest::CookieLoadControlAttribute, QNetworkRequest::Manual);
    request.setAttribute(QNetworkRequest::CookieSaveControlAttribute, QNetworkRequest::Manual);
    auto *reply = m_network->get(request);
    limitAnswer(reply, limit);
    connect(reply, &QNetworkReply::finished, this, [this, key, url, summary, redirects, reply] {
        reply->deleteLater();
        if (!reply->error() && reply->bytesAvailable() <= limit) {
            const auto redirect = reply->attribute(QNetworkRequest::RedirectionTargetAttribute).toUrl();
            if (!redirect.isEmpty() && redirects < 4 && allowed(url.resolved(redirect), summary))
                return download(key, url.resolved(redirect), summary, redirects + 1);
            if (reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt() == 200
                && (summary || reply->rawHeader("Content-Type").toLower().startsWith("image/"))) {
                const auto data = reply->readAll();
                const auto links = summary ? summaryLinks(data) : qMakePair(picture(data), QString());
                if (!links.first.isEmpty()) {
                    m_retry.remove(key);
                    store(key, data);
                    return finish(key, links.first, links.second);
                }
            }
        }
        m_retry[key].failed(reply);
        finish(key);
    });
}
