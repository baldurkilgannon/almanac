#pragma once

#include <chrono>

#include <QCoreApplication>
#include <QDateTime>
#include <QDeadlineTimer>
#include <QNetworkReply>

// Every request goes out as this: which app and version is asking, and where to
// reach whoever makes it. Nothing about the user.
inline QNetworkRequest asAlmanac(const QUrl &url) {
    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::UserAgentHeader,
                      "Almanac/" + QCoreApplication::applicationVersion() + " (+https://github.com/baldurkilgannon/almanac)");
    return request;
}

// Use elapsed time even if the clock is reset between visits.
class Retry {
public:
    bool ready() const { return deadline.hasExpired(); }
    void success() { failures = 0; }
    // The service itself said to wait.
    bool told() const { return limited; }

    static qint64 delay(int failures, int status, const QByteArray &after, const QDateTime &now) {
        constexpr int minutes[] = {1, 5, 15, 60};
        qint64 seconds = minutes[qBound(0, failures, 3)] * 60;
        if (status == 429)
            seconds = qMax(seconds, qint64(300));
        bool ok;
        const auto wait = after.trimmed().toLongLong(&ok);
        if (ok) {
            constexpr qint64 longest = std::chrono::duration_cast<std::chrono::seconds>(std::chrono::nanoseconds::max()).count();
            return qMax(seconds, qMin(wait, longest));
        }
        const auto date = QDateTime::fromString(QString::fromLatin1(after.trimmed()).replace(" GMT", " +0000"), Qt::RFC2822Date);
        return date.isValid() ? qMax(seconds, now.secsTo(date) + 1) : seconds;
    }

    void failed(QNetworkReply *reply) {
        const auto seconds = delay(failures, reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt(),
                                   reply->rawHeader("Retry-After"), QDateTime::currentDateTimeUtc());
        limited = !reply->rawHeader("Retry-After").isEmpty() || reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt() == 429;
        deadline.setRemainingTime(qMax(deadline.remainingTime(), seconds * 1000), Qt::PreciseTimer);
        failures = qMin(3, failures + 1);
    }

    // The longer of two waits for the same service.
    void join(const Retry &other) {
        failures = qMax(failures, other.failures);
        if (other.deadline.remainingTime() > deadline.remainingTime())
            deadline = other.deadline, limited = other.limited;
    }

private:
    int failures = 0;
    bool limited = false;
    QDeadlineTimer deadline;
};

// Bound unread data while it arrives, including replies of unknown length.
inline void limitAnswer(QNetworkReply *reply, qint64 bytes) {
    reply->setReadBufferSize(bytes + 1);
    QObject::connect(reply, &QNetworkReply::readyRead, reply, [reply, bytes] {
        if (reply->bytesAvailable() > bytes)
            reply->abort();
    });
}
