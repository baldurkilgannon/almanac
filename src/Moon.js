.pragma library

// The moon's phase from the real positions of the sun and moon, after Meeus,
// "Astronomical Algorithms", chapters 25 and 47, with the smallest terms left
// out. Phase times land within a few minutes. No network, no location.

var RAD = Math.PI / 180
var DAY = 86400000
var MONTH = 29.530588853

// D, M, M', F, millionths of a degree
var LONGITUDE = [
  [0, 0, 1, 0, 6288774], [2, 0, -1, 0, 1274027], [2, 0, 0, 0, 658314],
  [0, 0, 2, 0, 213618], [0, 1, 0, 0, -185116], [0, 0, 0, 2, -114332],
  [2, 0, -2, 0, 58793], [2, -1, -1, 0, 57066], [2, 0, 1, 0, 53322],
  [2, -1, 0, 0, 45758], [0, 1, -1, 0, -40923], [1, 0, 0, 0, -34720],
  [0, 1, 1, 0, -30383], [2, 0, 0, -2, 15327], [0, 0, 1, 2, -12528],
  [0, 0, 1, -2, 10980], [4, 0, -1, 0, 10675], [0, 0, 3, 0, 10034],
  [4, 0, -2, 0, 8548], [2, 1, -1, 0, -7888], [2, 1, 0, 0, -6766],
  [1, 0, -1, 0, -5163], [1, 1, 0, 0, 4987], [2, -1, 1, 0, 4036],
  [2, 0, 2, 0, 3994], [4, 0, 0, 0, 3861], [2, 0, -3, 0, 3665],
  [0, 1, -2, 0, -2689], [2, 0, -1, 2, -2602], [2, -1, -2, 0, 2390],
  [1, 0, 1, 0, -2348], [2, -2, 0, 0, 2236]
]
var LATITUDE = [[0, 0, 0, 1, 5128122], [0, 0, 1, 1, 280602], [0, 0, 1, -1, 277693], [2, 0, 0, -1, 173237]]

function wrap360(d) { return ((d % 360) + 360) % 360 }
function wrap180(d) { return wrap360(d + 180) - 180 }

function series(terms, D, M, Mp, F, E) {
  var sum = 0
  for (var i = 0; i < terms.length; i++) {
    var t = terms[i]
    sum += t[4] * Math.pow(E, Math.abs(t[1])) * Math.sin((t[0] * D + t[1] * M + t[2] * Mp + t[3] * F) * RAD)
  }
  return sum / 1e6
}

// How far the moon is ahead of the sun along the ecliptic, and its latitude.
function position(ms) {
  // 69 seconds: the gap between clock time and the time the formulas use.
  var T = ((ms + 69000) / DAY + 2440587.5 - 2451545) / 36525
  var D = 297.8501921 + 445267.1114034 * T - 0.0018819 * T * T
  var M = 357.5291092 + 35999.0502909 * T - 0.0001536 * T * T
  var Mp = 134.9633964 + 477198.8675055 * T + 0.0087414 * T * T
  var F = 93.272095 + 483202.0175233 * T - 0.0036539 * T * T
  var E = 1 - 0.002516 * T
  var moon = 218.3164477 + 481267.88123421 * T - 0.0015786 * T * T + series(LONGITUDE, D, M, Mp, F, E)
  var sun = 280.46646 + 36000.76983 * T + 0.0003032 * T * T
    + (1.914602 - 0.004817 * T) * Math.sin(M * RAD) + 0.019993 * Math.sin(2 * M * RAD)
    + 0.000289 * Math.sin(3 * M * RAD) - 0.00569
  return { ahead: wrap360(moon - sun), latitude: series(LATITUDE, D, M, Mp, F, E), moon: wrap360(moon), sun: wrap360(sun) }
}

// 0 new, 0.25 first quarter, 0.5 full, 0.75 last quarter.
function phase(ms) { return position(ms).ahead / 360 }

// The lit share of the disc, 0 to 1.
function illumination(ms) {
  var p = position(ms)
  return (1 - Math.cos(p.latitude * RAD) * Math.cos(p.ahead * RAD)) / 2
}

// When the moon is at `quarter` (0 new, 1 first, 2 full, 3 last) nearest `guess`.
function solve(quarter, guess) {
  var t = guess
  for (var i = 0; i < 12; i++) {
    var step = wrap180(position(t).ahead - quarter * 90) / 360 * MONTH * DAY
    t -= step
    if (Math.abs(step) < 1000) break
  }
  return t
}

// The first time after `ms` the moon reaches `quarter`.
function next(quarter, ms) {
  var t = solve(quarter, ms + wrap360(quarter * 90 - position(ms).ahead) / 360 * MONTH * DAY)
  return t > ms ? t : solve(quarter, t + MONTH * DAY)
}

function previousNew(ms) {
  var t = solve(0, ms - position(ms).ahead / 360 * MONTH * DAY)
  return t <= ms ? t : solve(0, t - MONTH * DAY)
}

// The next four principal phases, soonest first.
function upcoming(ms) {
  var out = []
  for (var q = 0; q < 4; q++) out.push({ quarter: q, ms: next(q, ms) })
  return out.sort(function(a, b) { return a.ms - b.ms })
}

// The tropical zodiac: twelve signs of 30 degrees from the March equinox.
var SIGNS = ["aries", "taurus", "gemini", "cancer", "leo", "virgo", "libra", "scorpio", "sagittarius", "capricorn", "aquarius", "pisces"]

// `body` is "moon" or "sun".
function sign(body, ms) { return SIGNS[Math.floor(position(ms)[body] / 30) % 12] }

// When `body` crosses into the sign after the one it is in, and which that is.
function nextSign(body, ms) {
  var perDay = 360 / (body === "moon" ? 27.321582 : 365.2422)
  var at = Math.floor(position(ms)[body] / 30)
  var edge = (at + 1) * 30
  var t = ms
  for (var i = 0; i < 12; i++) {
    var step = wrap180(edge - position(t)[body]) / perDay * DAY
    t += step
    if (Math.abs(step) < 1000) break
  }
  return { sign: SIGNS[(at + 1) % 12], ms: t }
}

var PRINCIPAL = ["phase.new", "phase.firstQuarter", "phase.full", "phase.lastQuarter"]
var BETWEEN = ["phase.waxingCrescent", "phase.waxingGibbous", "phase.waningGibbous", "phase.waningCrescent"]

// A principal phase is an instant; it names the twelve hours either side.
function nameKey(ms) {
  var quarters = position(ms).ahead / 90
  var nearest = Math.round(quarters) % 4
  if (Math.abs(solve(nearest, ms) - ms) <= DAY / 2) return PRINCIPAL[nearest]
  return BETWEEN[Math.floor(quarters) % 4]
}
