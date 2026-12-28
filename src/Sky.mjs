// The sky over a place at a moment: where the stars, planets, Sun and Moon stand,
// when the planets can be seen in a night, and what is coming up. Heights and
// directions are in degrees, directions clockwise from north.

import { Body, Equator, Horizon, Illumination, Observer, Rotation_EQJ_HOR, SearchAltitude, SearchLocalSolarEclipse, SearchLunarEclipse,
    NextLocalSolarEclipse, NextLunarEclipse, SearchRiseSet } from "./astro/lib/astronomy.mjs"

export const MINUTE = 60000, HOUR = 3600000, DAY = 86400000
export const PLANETS = ["Mercury", "Venus", "Mars", "Jupiter", "Saturn"]
const RAD = Math.PI / 180

export function observer(place) { return new Observer(place.latitude, place.longitude, 0) }

// Turns places among the stars (right ascension and declination in degrees,
// J2000) into { up, way } for one moment, quickly enough for thousands.
export function turner(ms, seer) {
    const m = Rotation_EQJ_HOR(new Date(ms), seer).rot
    return (ra, dec) => {
        const c = Math.cos(dec * RAD), v = [c * Math.cos(ra * RAD), c * Math.sin(ra * RAD), Math.sin(dec * RAD)]
        const [north, west, up] = [0, 1, 2].map(i => m[0][i] * v[0] + m[1][i] * v[1] + m[2][i] * v[2])
        return { up: Math.asin(Math.max(-1, Math.min(1, up))) / RAD, way: (Math.atan2(-west, north) / RAD + 360) % 360 }
    }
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
export const SHOWERS = [
    { key: "quadrantids", month: 0, date: 3, rate: 80 }, { key: "lyrids", month: 3, date: 22, rate: 18 }, { key: "etaAquariids", month: 4, date: 5, rate: 50 },
    { key: "perseids", month: 7, date: 12, rate: 100 }, { key: "orionids", month: 9, date: 21, rate: 20 }, { key: "leonids", month: 10, date: 17, rate: 15 },
    { key: "geminids", month: 11, date: 13, rate: 120 }, { key: "ursids", month: 11, date: 22, rate: 10 }
]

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
