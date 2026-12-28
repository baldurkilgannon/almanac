// Birth charts and the day's transits. Positions come from astronomy-engine
// (lib/, MIT); this file adds the astrology: tropical signs, whole-sign houses,
// aspects, and which of them the day's reading is about.

import { Ecliptic, GeoVector, SiderealTime } from "./lib/astronomy.mjs"

export const DAY = 86400000
export const SIGNS = ["aries", "taurus", "gemini", "cancer", "leo", "virgo", "libra", "scorpio", "sagittarius", "capricorn", "aquarius", "pisces"]
export const BODIES = ["Sun", "Moon", "Mercury", "Venus", "Mars", "Jupiter", "Saturn", "Uranus", "Neptune", "Pluto"]

const RAD = Math.PI / 180
const wrap360 = d => ((d % 360) + 360) % 360
const wrap180 = d => wrap360(d + 180) - 180

export function longitude(body, ms) { return Ecliptic(GeoVector(body, new Date(ms), true)).elon }
export function signOf(lon) { return SIGNS[Math.floor(wrap360(lon) / 30) % 12] }

export function positions(ms) {
  return BODIES.map(body => {
    const lon = longitude(body, ms)
    const moved = wrap180(longitude(body, ms + DAY / 4) - lon)
    return { body, lon, sign: signOf(lon), degree: Math.floor(lon % 30), retrograde: moved < 0 }
  })
}

// Where the zodiac crosses the eastern horizon and the meridian.
export function angles(ms, latitude, longitudeEast) {
  const tilt = (23.439291 - 0.0130042 * (ms - 946728000000) / DAY / 36525) * RAD
  const sky = wrap360(SiderealTime(new Date(ms)) * 15 + longitudeEast) * RAD
  const lat = latitude * RAD
  return {
    ascendant: wrap360(Math.atan2(Math.cos(sky), -(Math.sin(sky) * Math.cos(tilt) + Math.tan(lat) * Math.sin(tilt))) / RAD),
    midheaven: wrap360(Math.atan2(Math.sin(sky), Math.cos(sky) * Math.cos(tilt)) / RAD)
  }
}

// birth: { ms, latitude, longitude, timeKnown }. Without a time there is no
// ascendant, so houses are counted from the Sun's sign, as newspapers do.
export function natal(birth) {
  const planets = positions(birth.ms)
  const chart = { planets, timeKnown: birth.timeKnown, ascendant: null, midheaven: null }
  if (birth.timeKnown) Object.assign(chart, angles(birth.ms, birth.latitude, birth.longitude))
  chart.firstHouse = Math.floor((birth.timeKnown ? chart.ascendant : planets[0].lon) / 30)
  // The Moon covers about 13 degrees a day, so without a time its sign may be a guess.
  chart.moonCertain = birth.timeKnown
    || signOf(longitude("Moon", birth.ms - DAY / 2)) === signOf(longitude("Moon", birth.ms + DAY / 2))
  return chart
}

// Whole signs: the first house is the whole of the rising sign. 1 to 12.
export function houseOf(chart, lon) { return ((Math.floor(wrap360(lon) / 30) - chart.firstHouse + 12) % 12) + 1 }

const ASPECTS = [
  { name: "conjunct", angle: 0, tone: "meet" }, { name: "sextile", angle: 60, tone: "flow" },
  { name: "square", angle: 90, tone: "clash" }, { name: "trine", angle: 120, tone: "flow" },
  { name: "opposite", angle: 180, tone: "clash" }
]

export function aspectBetween(a, b) {
  const apart = Math.abs(wrap180(a - b))
  let best = null
  for (const x of ASPECTS) {
    const orb = Math.abs(apart - x.angle)
    if (!best || orb < best.orb) best = { name: x.name, tone: x.tone, orb }
  }
  return best
}

// How close, in degrees, each moving planet must be to count, and its weight.
// The Moon's is half a day's travel: exact some time that day.
const FAST = { Moon: [6.5, 0.7], Sun: [1.2, 1], Mercury: [1.5, 0.9], Venus: [1.5, 1], Mars: [1.5, 1.1] }
const SLOW = { Jupiter: [2, 0.9], Saturn: [2, 1], Uranus: [1.5, 1], Neptune: [1.5, 0.9], Pluto: [1.5, 1] }
const POINTS = { Sun: 1.2, Moon: 1.2, Ascendant: 1.2, Mercury: 1, Venus: 1, Mars: 1, Midheaven: 1, Jupiter: 0.8, Saturn: 0.8 }

function natalPoints(chart) {
  const points = chart.planets.filter(p => p.body in POINTS && (p.body !== "Moon" || chart.timeKnown))
    .map(p => ({ point: p.body, lon: p.lon }))
  if (chart.timeKnown) points.push({ point: "Ascendant", lon: chart.ascendant }, { point: "Midheaven", lon: chart.midheaven })
  return points
}

export function transits(chart, sky, table) {
  const found = []
  for (const p of sky) {
    if (!(p.body in table)) continue
    const [reach, weight] = table[p.body]
    for (const n of natalPoints(chart)) {
      const a = aspectBetween(p.lon, n.lon)
      if (a.orb <= reach) found.push({ body: p.body, point: n.point, name: a.name, tone: a.tone, orb: a.orb, score: weight * POINTS[n.point] * (1 - 0.7 * a.orb / reach) })
    }
  }
  return found.sort((a, b) => b.score - a.score)
}

// What the reading for the day around `noon` is made of.
export function daily(chart, noon) {
  const sky = positions(noon)
  const moon = sky[1]
  const day = Math.floor(noon / DAY)
  const fast = transits(chart, sky, FAST)
  const slow = transits(chart, sky, SLOW)
  return {
    sky, moonSign: moon.sign,
    house: houseOf(chart, moon.lon),
    variant: ((day % 2) + 2) % 2,
    main: fast[0] || null,
    background: slow[0] || null,
    mercuryRetrograde: sky[2].retrograde
  }
}

const ELEMENTS = ["fire", "earth", "air", "water"]

// The element holding clearly the most of the seven personal and social
// planets and the rising sign, or "" when none does.
export function strongestElement(chart) {
  const count = [0, 0, 0, 0]
  chart.planets.slice(0, 7).forEach((p, i) => { count[Math.floor(p.lon / 30) % 4] += i < 2 ? 2 : 1 })
  if (chart.timeKnown) count[Math.floor(chart.ascendant / 30) % 4] += 2
  const order = [0, 1, 2, 3].sort((a, b) => count[b] - count[a])
  return count[order[0]] > count[order[1]] ? ELEMENTS[order[0]] : ""
}

// The closest aspects within the birth chart. Two slow planets are left out:
// everyone born that year has them.
export function natalAspects(chart, limit) {
  const found = [], slow = ["Uranus", "Neptune", "Pluto"]
  const list = chart.planets.filter(p => p.body !== "Moon" || chart.timeKnown)
  for (let i = 0; i < list.length; i++) for (let k = i + 1; k < list.length; k++) {
    if (slow.includes(list[i].body) && slow.includes(list[k].body)) continue
    const a = aspectBetween(list[i].lon, list[k].lon)
    if (a.orb <= (a.name === "sextile" ? 4 : 6)) found.push({ a: list[i].body, b: list[k].body, name: a.name, orb: a.orb })
  }
  return found.sort((x, y) => x.orb - y.orb).slice(0, limit)
}
