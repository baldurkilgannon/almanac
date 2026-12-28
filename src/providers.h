#pragma once

#include <QJsonObject>
#include <QTimeZone>
#include <QVariantMap>

// Times are town wall-clock fields on a UTC scale, as expected by HourStrip.
struct Forecast {
    QVariantMap now;
    QVariantList days, hours;
    QTimeZone zone;
    double rainBefore = qQNaN();
};

struct Provider {
    QString name;
    QString endpoint;
    int interval;
    bool (*decode)(const QJsonObject &, Forecast &);
    static const Provider *find(const QString &name);
};
