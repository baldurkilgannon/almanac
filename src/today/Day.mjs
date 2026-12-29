// The sun's and moon's day over a place, and the feeding times anglers and hunters
// work out from the moon. Everything is in milliseconds, 0 for what doesn't happen.

import { Body, Equator, Horizon, Observer, SearchAltitude, SearchHourAngle, SearchRiseSet } from "./astro/lib/astronomy.mjs"

const HOUR = 3600000, DAY = 86400000

// The day from `start` to `end`, the place's own midnights: 23 or 25 hours when the clocks change.
export function day(start, place, end = start + DAY) {
    const seer = new Observer(place.latitude, place.longitude, 0), from = new Date(start), long = (end - start) / DAY
    const time = found => found && found.date.getTime() < end ? found.date.getTime() : 0
    const over = (body, angle) => time(SearchHourAngle(body, seer, angle, from).time)
    return {
        start,
        dawn: time(SearchAltitude(Body.Sun, seer, 1, from, long, -6)), rise: time(SearchRiseSet(Body.Sun, seer, 1, from, long)),
        noon: over(Body.Sun, 0),
        set: time(SearchRiseSet(Body.Sun, seer, -1, from, long)), dusk: time(SearchAltitude(Body.Sun, seer, -1, from, long, -6)),
        moonrise: time(SearchRiseSet(Body.Moon, seer, 1, from, long)), moonset: time(SearchRiseSet(Body.Moon, seer, -1, from, long)),
        over: over(Body.Moon, 0), under: over(Body.Moon, 12)
    }
}

// How high the sun and the moon stand over a place, in degrees.
export function heights(ms, place) {
    const seer = new Observer(place.latitude, place.longitude, 0), when = new Date(ms)
    const height = body => {
        const at = Equator(body, when, seer, true, true)
        return Horizon(when, seer, at.ra, at.dec, "normal").altitude
    }
    return { sun: height(Body.Sun), moon: height(Body.Moon) }
}

// Two hours round the moon overhead and underfoot, one round its rising and setting.
export function feeding(day) {
    return [["over", 1], ["under", 1], ["moonrise", 0.5], ["moonset", 0.5]].filter(([key]) => day[key] > 0)
        .map(([key, half]) => ({ key, major: half === 1, at: day[key], from: day[key] - half * HOUR, to: day[key] + half * HOUR }))
        .sort((a, b) => a.at - b.at)
}

// 1 to 4: better near new and full moon, and when a feeding time meets sunrise or sunset.
export function rating(day, phase) {
    const pull = Math.abs(Math.cos(2 * Math.PI * phase))
    const meets = feeding(day).some(f => [day.rise, day.set].some(sun => sun > 0 && Math.abs(f.at - sun) < HOUR))
    return 1 + (pull > 0.5 ? 1 : 0) + (pull > 0.9 ? 1 : 0) + (meets ? 1 : 0)
}
