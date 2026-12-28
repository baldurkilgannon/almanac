// Two birth charts compared (synastry): which of one person's planets stand at
// a meaningful angle to the other's, and what that adds up to.

import { aspectBetween } from "./Chart.mjs"

// The pairs there is something to say about, in the order they are named, and
// the side of a relationship each belongs to, with its weight there.
export const PAIRS = {
  "Sun-Moon": { spark: 0.5, feeling: 1 }, "Sun-Sun": { talk: 0.5, feeling: 0.5 }, "Moon-Moon": { feeling: 1 },
  "Venus-Mars": { spark: 1.2 }, "Venus-Venus": { spark: 0.6, feeling: 0.5 }, "Mars-Mars": { spark: 0.7 },
  "Moon-Venus": { feeling: 1 }, "Sun-Venus": { spark: 0.8 }, "Sun-Mars": { spark: 0.8 }, "Moon-Mars": { spark: 0.5, feeling: 0.4 },
  "Mercury-Mercury": { talk: 1.2 }, "Sun-Mercury": { talk: 0.9 }, "Moon-Mercury": { talk: 0.9 }, "Mercury-Venus": { talk: 0.7 },
  "Mercury-Mars": { talk: 0.7 }, "Sun-Saturn": { staying: 1 }, "Moon-Saturn": { staying: 1 }, "Venus-Saturn": { staying: 1 },
  "Mercury-Saturn": { staying: 0.6, talk: 0.3 }, "Sun-Jupiter": { staying: 0.7 }, "Moon-Jupiter": { staying: 0.7 }, "Venus-Jupiter": { staying: 0.7 },
  "Sun-Ascendant": { spark: 0.7 }, "Moon-Ascendant": { feeling: 0.8 }, "Venus-Ascendant": { spark: 0.8 }, "Mars-Ascendant": { spark: 0.6 }
}
export const SIDES = ["spark", "feeling", "talk", "staying"]

// Without a birth time the Moon may be 7 degrees off and there is no ascendant.
function points(chart) {
  const list = chart.planets.slice(0, 7).filter(p => p.body !== "Moon" || chart.timeKnown).map(p => ({ point: p.body, lon: p.lon }))
  if (chart.timeKnown) list.push({ point: "Ascendant", lon: chart.ascendant })
  return list
}

// { a, b: the planets of the first and the second person; pair, name, tone, orb, score }
// Attraction is left out of it when either is a child: family is true.
export function aspects(first, second, family) {
  const found = []
  for (const p of points(first)) for (const q of points(second)) {
    const pair = `${p.point}-${q.point}` in PAIRS ? `${p.point}-${q.point}` : `${q.point}-${p.point}`
    if (!(pair in PAIRS) || (family && "spark" in PAIRS[pair])) continue
    const x = aspectBetween(p.lon, q.lon), reach = x.name === "sextile" ? 4 : 6
    if (x.orb > reach) continue
    const weight = Math.max(...Object.values(PAIRS[pair]))
    found.push({ a: p.point, b: q.point, pair, name: x.name, tone: easy(pair, x) ? "easy" : "hard", orb: x.orb, score: weight * (1 - 0.6 * x.orb / reach) })
  }
  return found.sort((x, y) => y.score - x.score)
}

// Two planets together blend well, except where one of them is the strict or
// the hot-headed one.
function easy(pair, aspect) {
  if (aspect.tone !== "meet") return aspect.tone === "flow"
  return !["Sun-Saturn", "Moon-Saturn", "Venus-Saturn", "Mercury-Saturn", "Mars-Mars", "Moon-Mars", "Mercury-Mars"].includes(pair)
}

// Sums for a side: ease adds, friction takes away less than ease adds, since a
// link that rubs is still a link.
export function sums(found) {
  const total = { spark: 0, feeling: 0, talk: 0, staying: 0 }
  for (const x of found) for (const side in PAIRS[x.pair]) total[side] += PAIRS[x.pair][side] * (1 - 0.6 * x.orb / 6) * (x.tone === "easy" ? 1 : -0.6)
  return total
}

// How each side compares with 12,000 couples picked at random, 1 (among the
// lowest fifth) to 5 (the highest), or 0 where it can't be told.
const FIFTHS = { spark: [-0.07, 0.47, 0.97, 1.61], feeling: [-0.18, 0.24, 0.65, 1.18], talk: [-0.24, 0.23, 0.65, 1.21], staying: [-0.32, 0.17, 0.65, 1.24] }
const FIFTHS_NO_TIME = { spark: [-0.25, 0.11, 0.57, 1.09], talk: [-0.28, 0.12, 0.54, 1.01], staying: [-0.37, 0, 0.46, 0.96] }
export function levels(first, second, found, family) {
  const total = sums(found), cuts = first.timeKnown && second.timeKnown ? FIFTHS : FIFTHS_NO_TIME
  return SIDES.filter(side => !family || side !== "spark").map(side => ({ side, level: cuts[side] ? 1 + cuts[side].filter(c => total[side] >= c).length : 0 }))
}
