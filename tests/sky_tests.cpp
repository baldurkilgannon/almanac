// The night sky, against the astronomy it is made from.

#include "support/testing.h"

#include <QFile>
#include <QJSEngine>
#include <QTemporaryDir>

class SkyTests : public QObject {
    Q_OBJECT

private slots:
    void skyAgreesWithTheAstronomy() {
        QTemporaryDir dir;
        QFile script(dir.path() + "/Check.mjs");
        QVERIFY(script.open(QIODevice::WriteOnly));
        script.write("import * as Sky from 'qrc:/Sky.mjs'\n"
                     "import * as A from 'qrc:/astro/lib/astronomy.mjs'\n"
                     "const seer = Sky.observer({ latitude: 38.58, longitude: -121.49 }), RAD = Math.PI / 180\n"
                     // The quick way of turning stars against the library's own, all over the sky and the year.
                     "export function worst() { let worst = 0; for (let i = 0; i < 60; i++) { const ms = Date.UTC(2026, 0, 1) + i * 6.1 * Sky.DAY, ra = i * 37 % 360, dec = -85 + i * 29 % 170\n"
                     "  const o = Sky.turner(ms, seer)(ra, dec), t = A.MakeTime(new Date(ms)), e = A.EquatorFromVector(A.RotateVector(A.Rotation_EQJ_EQD(t), A.VectorFromSphere(new A.Spherical(dec, ra, 1), t))), h = A.Horizon(t, seer, e.ra, e.dec)\n"
                     "  worst = Math.max(worst, Math.abs(o.up - h.altitude), Math.abs((o.way - h.azimuth + 540) % 360 - 180) * Math.cos(o.up * RAD)) } return worst }\n"
                     "export function eclipses() { return Sky.coming(Date.UTC(2026, 11, 28, 20), seer).filter(e => e.kind !== 'shower').map(e => e.kind + new Date(e.ms).toISOString().slice(0, 10)).join(' ') }\n"
                     "export function midsummer() { const n = Sky.night(Date.UTC(2026, 5, 21, 10), Sky.observer({ latitude: 69.6, longitude: 18.9 })); return n.set + n.dark + n.rise }\n");
        script.write(R"(
export function lensChecks() {
    for (const [w, h] of [[350, 850], [1164, 400]]) {
        for (const field of [12, 70, 100, 220]) {
            for (const up of [-60, -4, -3.99, 0, 3.99, 4, 90]) {
                const lens = Sky.lens(180, up, field, w, h), edge = Sky.horizon(lens, up, h)
                for (const x of [0, w / 2, w]) for (const y of [0, h / 2, h]) {
                    const at = lens.aim(x, y), p = lens.see(Sky.vector(at.up, at.way))
                    if (!p || Math.hypot(p.x - x, p.y - y) > 0.00001) return false
                    const inside = edge.radius ? Math.hypot(x - w / 2, y - edge.y) < edge.radius : y < edge.y
                    if (Math.abs(at.up) > 0.001 && (inside === edge.sky) !== (at.up > 0)) return false
                }
            }
        }
    }
    const east = Sky.vector(0, 90)
    return Sky.lens(0, 0, 220, 400, 300).see(east).x > 200 &&
           Sky.lens(180, 0, 220, 400, 300).see(east).x < 200
}
export function showerChecks() {
    const on = (y, m, d) => Sky.showers(new Date(y, m, d, 23).getTime()).map(s => s.key).join(" ")
    // Over New Year from both sides, two at once, and none in March.
    if (on(2026, 11, 30) !== "quadrantids" || on(2027, 0, 5) !== "quadrantids" || on(2026, 2, 1) !== "" || on(2026, 9, 21) !== "orionids") return false
    if (Sky.showers(new Date(2026, 7, 12, 23).getTime())[0].strength !== 1) return false
    const from = { up: 40, way: 100 }
    for (const side of [0, 90, 200]) if (Math.abs(Sky.apart(from, Sky.towards(Sky.beside(from, side, 25))) - 25) > 0.0001) return false
    return Sky.towards(Sky.beside(from, 0, 10)).up > 49.99 && Sky.towards(Sky.beside(from, 90, 10)).way > 100
}
export function riseChecks() {
    const noon = Date.UTC(2026, 5, 21, 12)
    for (const latitude of [-90, -55, 75, 90]) {
        const here = Sky.observer({ latitude, longitude: 0 })
        const sun = ms => Sky.where("Sun", ms, here).up
        const rise = Sky.rises(noon, sun)
        if (latitude === -55) {
            if (!(rise > noon && sun(rise - Sky.MINUTE) < 0 && sun(rise + Sky.MINUTE) > 0)) return false
        } else if (rise || (sun(noon) > 0) !== (latitude > 0)) return false
    }
    return Sky.rises(noon, ms => ms - noon - 17 * Sky.MINUTE) === noon + 17 * Sky.MINUTE
}
)");
        script.close();
        QJSEngine engine;
        const QJSValue check = engine.importModule(script.fileName());
        QVERIFY2(!check.isError(), qPrintable(check.toString()));
        QCOMPARE(check.property("lensChecks").call().toString(), QString("true"));
        QCOMPARE(check.property("riseChecks").call().toString(), QString("true"));
        QCOMPARE(check.property("showerChecks").call().toString(), QString("true"));
        QVERIFY(check.property("worst").call().toNumber() < 0.0001);
        QCOMPARE(check.property("eclipses").call().toString(), QString("lunar2028-01-12 solar2029-01-14"));
        QCOMPARE(check.property("midsummer").call().toNumber(), 0.0);
    }
};

ALMANAC_PART("sky", SkyTests)
#include "sky_tests.moc"
