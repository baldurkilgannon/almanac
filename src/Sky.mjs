// The sky over a place at a moment: where the stars, planets, Sun and Moon stand,
// when the planets can be seen in a night, and what is coming up. Heights and
// directions are in degrees, directions clockwise from north.

import { Body, Equator, Horizon, Illumination, Observer, Refraction, Rotation_EQJ_HOR, SearchAltitude, SearchLocalSolarEclipse, SearchLunarEclipse,
    NextLocalSolarEclipse, NextLunarEclipse, SearchRiseSet } from "./astro/lib/astronomy.mjs"

export const MINUTE = 60000, HOUR = 3600000, DAY = 86400000
export const PLANETS = ["Mercury", "Venus", "Mars", "Jupiter", "Saturn"]
const RAD = Math.PI / 180

export function observer(place) { return new Observer(place.latitude, place.longitude, 0) }

// Directions as arrows of length 1: [north, east, up].
export function vector(up, way) {
    const c = Math.cos(up * RAD)
    return [c * Math.cos(way * RAD), c * Math.sin(way * RAD), Math.sin(up * RAD)]
}
export function towards(v) { return { up: Math.asin(Math.max(-1, Math.min(1, v[2]))) / RAD, way: (Math.atan2(v[1], v[0]) / RAD + 360) % 360 } }
export function apart(a, b) {
    const p = vector(a.up, a.way), q = vector(b.up, b.way)
    return Math.acos(Math.max(-1, Math.min(1, p[0] * q[0] + p[1] * q[1] + p[2] * q[2]))) / RAD
}

// Looking out from the middle of the sphere at { way, up }, with `field` degrees
// across the width. Stereographic, so constellations keep their shapes even at
// the edges and more than half the sphere can be shown.
//   see(vector)  the point { x, y }, or null for what is right behind you
//   aim(x, y)    the direction { up, way } at a point
//   degrees      how many a pixel covers in the middle
export function lens(way, up, field, width, height) {
    const F = vector(up, way), U = vector(up + 90, way), R = vector(0, way + 90)
    const size = width / 2 / Math.tan(field * RAD / 4)
    return {
        size, degrees: 2 / size / RAD,
        see(v) {
            const z = 1 + v[0] * F[0] + v[1] * F[1] + v[2] * F[2]
            if (z < 1e-10) return null
            return { x: width / 2 + size * (v[0] * R[0] + v[1] * R[1]) / z, y: height / 2 - size * (v[0] * U[0] + v[1] * U[1] + v[2] * U[2]) / z }
        },
        aim(x, y) {
            const X = (x - width / 2) / size, Y = (height / 2 - y) / size, r = X * X + Y * Y
            return towards([0, 1, 2].map(i => ((1 - r) * F[i] + 2 * X * R[i] + 2 * Y * U[i]) / (1 + r)))
        }
    }
}

// The projected horizon is a circle about the zenith or nadir. Near level
// its centre goes to infinity, so use the tangent at the middle instead.
export function horizon(lens, up, height) {
    const tilt = up * RAD
    if (Math.abs(tilt) < 0.0001) return { y: height / 2 + lens.size * Math.tan(tilt / 2), radius: 0, sky: true }
    return { y: height / 2 - lens.size / Math.tan(tilt), radius: lens.size / Math.abs(Math.sin(tilt)), sky: up > 0 }
}

// Turns places among the stars (right ascension and declination in degrees,
// J2000) into arrows for one moment, quickly enough for thousands.
export function pointer(ms, seer) {
    const m = Rotation_EQJ_HOR(new Date(ms), seer).rot
    return (ra, dec) => {
        const c = Math.cos(dec * RAD), x = c * Math.cos(ra * RAD), y = c * Math.sin(ra * RAD), z = Math.sin(dec * RAD)
        return [m[0][0] * x + m[1][0] * y + m[2][0] * z, -(m[0][1] * x + m[1][1] * y + m[2][1] * z), m[0][2] * x + m[1][2] * y + m[2][2] * z]
    }
}

// Match the apparent heights of the planets on the dome.
export function apparent(v) {
    const at = towards(v)
    at.up += Refraction("normal", at.up)
    return at
}

// The same as { up, way }.
export function turner(ms, seer) {
    const point = pointer(ms, seer)
    return (ra, dec) => towards(point(ra, dec))
}

// The first time in the day after `ms` that something comes over the horizon,
// or 0. `height` gives its height at a time.
export function rises(ms, height) {
    let last = height(ms)
    for (let t = ms + 10 * MINUTE; t <= ms + DAY; t += 10 * MINUTE) {
        const now = height(t)
        if (last < 0 && now >= 0) return t - 10 * MINUTE * now / (now - last)
        last = now
    }
    return 0
}

export function where(body, ms, seer) {
    const date = new Date(ms), at = Equator(body, date, seer, true, true), h = Horizon(date, seer, at.ra, at.dec, "normal")
    return { body, up: h.altitude, way: h.azimuth }
}

function time(found) { return found ? found.date.getTime() : 0 }

// The night that begins on the evening after `noon`: 0 for what doesn't happen,
// as in a summer night that never gets dark.
export function night(noon, seer) {
    const sun = (direction, height, from) => time(height === 0 ? SearchRiseSet(Body.Sun, seer, direction, new Date(from), 1) : SearchAltitude(Body.Sun, seer, direction, new Date(from), 1, height))
    const set = sun(-1, 0, noon), dusk = sun(-1, -6, noon), dark = sun(-1, -18, noon)
    return { set, dusk, dark, rise: sun(1, 0, noon + 6 * HOUR), dawn: sun(1, -6, noon + 6 * HOUR), light: dark ? sun(1, -18, dark) : 0 }
}

// When in that night each planet stands clear of the horizon in a dusky or dark
// sky: { body, from, to, way (at its highest), up, magnitude }, or only { body }.
export function planets(noon, seer) {
    const steps = []
    for (let ms = noon; ms <= noon + DAY; ms += 15 * MINUTE) if (where(Body.Sun, ms, seer).up < -5) steps.push(ms)
    return PLANETS.map(body => {
        const seen = steps.map(ms => Object.assign(where(body, ms, seer), { ms })).filter(p => p.up > 8)
        if (seen.length === 0) return { body, from: 0 }
        const best = seen.reduce((a, b) => b.up > a.up ? b : a)
        return { body, from: seen[0].ms, to: seen[seen.length - 1].ms, way: best.way, up: best.up, best: best.ms, magnitude: Illumination(body, new Date(best.ms)).mag }
    })
}

export function moonLit(ms) { return Illumination(Body.Moon, new Date(ms)).phase_fraction }

// The nights the best known meteor showers peak, by month and day.
// `at` is the point the meteors seem to come from (right ascension and declination),
// `from` and `to` the days before and after the peak when some can be seen.
export const SHOWERS = [
    { key: "quadrantids", month: 0, date: 3, rate: 80, at: [230, 49], from: 7, to: 9 }, { key: "lyrids", month: 3, date: 22, rate: 18, at: [271, 34], from: 8, to: 8 },
    { key: "etaAquariids", month: 4, date: 5, rate: 50, at: [338, -1], from: 16, to: 23 }, { key: "perseids", month: 7, date: 12, rate: 100, at: [48, 58], from: 26, to: 12 },
    { key: "orionids", month: 9, date: 21, rate: 20, at: [95, 16], from: 19, to: 17 }, { key: "leonids", month: 10, date: 17, rate: 15, at: [152, 22], from: 11, to: 13 },
    { key: "geminids", month: 11, date: 13, rate: 120, at: [112, 33], from: 9, to: 7 }, { key: "ursids", month: 11, date: 22, rate: 10, at: [217, 76], from: 5, to: 4 }
]

// Those going on at a moment: { key, place, peak, strength }, with strength 1 at the peak.
export function showers(ms) {
    const list = [], year = new Date(ms).getFullYear()
    for (const s of SHOWERS) for (const y of [year - 1, year, year + 1]) {
        const peak = new Date(y, s.month, s.date, 23).getTime(), days = (ms - peak) / DAY
        if (days >= -s.from && days <= s.to) list.push({ key: s.key, place: s.at, peak, strength: Math.pow(1 - Math.abs(days) / ((days < 0 ? s.from : s.to) + 1), 2) })
    }
    return list
}

// The arrow `far` degrees from a direction, off to `side` (degrees round it).
export function beside(at, side, far) {
    const F = vector(at.up, at.way), U = vector(at.up + 90, at.way), R = vector(0, at.way + 90), c = Math.cos(far * RAD), s = Math.sin(far * RAD)
    return F.map((f, i) => c * f + s * (Math.cos(side * RAD) * U[i] + Math.sin(side * RAD) * R[i]))
}

// The next showers and the eclipses that can be seen from here, soonest first.
export function coming(now, seer) {
    const list = [], start = new Date(now), year = start.getFullYear(), today = new Date(year, start.getMonth(), start.getDate()).getTime()
    for (const y of [year, year + 1]) for (const s of SHOWERS) {
        const ms = new Date(y, s.month, s.date, 23).getTime()
        if (ms >= today) list.push({ kind: "shower", key: s.key, ms, rate: s.rate, moon: moonLit(ms) })
    }
    list.splice(4)
    let lunar = SearchLunarEclipse(start), found = 0
    for (let i = 0; i < 12 && found < 2; ++i, lunar = NextLunarEclipse(lunar.peak)) {
        const ms = lunar.peak.date.getTime()
        // The faint outer shadow alone is hardly noticed.
        if (lunar.kind === "penumbral" || where(Body.Moon, ms, seer).up < 2) continue
        list.push({ kind: "lunar", key: "eclipse", ms, total: lunar.kind === "total" })
        ++found
    }
    let solar = SearchLocalSolarEclipse(start, seer)
    for (let i = 0; i < 12; ++i, solar = NextLocalSolarEclipse(solar.peak.time, seer)) {
        if (solar.peak.altitude < 1 || solar.obscuration < 0.02) continue
        list.push({ kind: "solar", key: "eclipse", ms: solar.peak.time.date.getTime(), total: solar.kind === "total", covered: solar.obscuration })
        break
    }
    return list.sort((a, b) => a.ms - b.ms)
}
