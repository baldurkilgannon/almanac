.pragma library
.import "Moon.js" as Moon

// The year's turning points. The four solar ones are worked out from the Sun's
// place, the four between them keep their customary dates, and each is half a
// year away south of the equator. Days are the computer's own time zone's.

var DAY = 86400000

// The Sun's longitude at each, going round from the winter solstice.
var WHEEL = [
    { key: "yule", sun: 270 }, { key: "imbolc", sun: 315, month: 1, date: 1 },
    { key: "ostara", sun: 0 }, { key: "beltane", sun: 45, month: 4, date: 1 },
    { key: "litha", sun: 90 }, { key: "lughnasadh", sun: 135, month: 7, date: 1 },
    { key: "mabon", sun: 180 }, { key: "samhain", sun: 225, month: 9, date: 31 }
]

var FEASTS = [
    { key: "twelfthNight", month: 0, date: 5 }, { key: "candlemas", month: 1, date: 2 },
    { key: "walpurgis", month: 3, date: 30 }, { key: "midsummer", month: 5, date: 24 },
    { key: "michaelmas", month: 8, date: 29 }, { key: "allHallows", month: 10, date: 1 },
    { key: "allSouls", month: 10, date: 2 }, { key: "martinmas", month: 10, date: 11 },
    { key: "stLucy", month: 11, date: 13 }
]

// Holidays as on a wall calendar. By date, by weekday (nth of the month, -1 for the
// last, or the last one before a date), or in days from Easter. Without `in`, everywhere.
var ENGLISH = ["US", "CA", "GB", "IE", "AU", "NZ"]
var HOLIDAYS = [
    { key: "newYear", month: 0, date: 1 }, { key: "australiaDay", month: 0, date: 26, in: ["AU"] },
    { key: "kingDay", month: 0, weekday: 1, nth: 3, in: ["US"] }, { key: "groundhogDay", month: 1, date: 2, in: ["US", "CA"] },
    { key: "waitangiDay", month: 1, date: 6, in: ["NZ"] }, { key: "valentines", month: 1, date: 14 },
    { key: "presidentsDay", month: 1, weekday: 1, nth: 3, in: ["US"] }, { key: "stPatrick", month: 2, date: 17, in: ENGLISH },
    { key: "motheringSunday", easter: -21, in: ["GB", "IE"] }, { key: "aprilFools", month: 3, date: 1 },
    { key: "goodFriday", easter: -2 }, { key: "easter", easter: 0 }, { key: "earthDay", month: 3, date: 22 },
    { key: "anzacDay", month: 3, date: 25, in: ["AU", "NZ"] }, { key: "workersDay", month: 4, date: 1, not: ENGLISH },
    { key: "mothersDay", month: 4, weekday: 0, nth: 2, in: ["US", "CA", "AU", "NZ"] },
    { key: "victoriaDay", month: 4, weekday: 1, before: 25, in: ["CA"] }, { key: "memorialDay", month: 4, weekday: 1, nth: -1, in: ["US"] },
    { key: "juneteenth", month: 5, date: 19, in: ["US"] }, { key: "fathersDay", month: 5, weekday: 0, nth: 3, in: ["US", "CA", "GB", "IE"] },
    { key: "canadaDay", month: 6, date: 1, in: ["CA"] }, { key: "independenceDay", month: 6, date: 4, in: ["US"] },
    { key: "laborDay", month: 8, weekday: 1, nth: 1, in: ["US", "CA"] }, { key: "fathersDay", month: 8, weekday: 0, nth: 1, in: ["AU", "NZ"] },
    { key: "columbusDay", month: 9, weekday: 1, nth: 2, in: ["US"] }, { key: "thanksgiving", month: 9, weekday: 1, nth: 2, in: ["CA"] },
    { key: "halloween", month: 9, date: 31 }, { key: "bonfireNight", month: 10, date: 5, in: ["GB"] },
    { key: "veteransDay", month: 10, date: 11, in: ["US"] }, { key: "remembranceDay", month: 10, date: 11, in: ["CA", "GB", "AU", "NZ"] },
    { key: "thanksgiving", month: 10, weekday: 4, nth: 4, in: ["US"] }, { key: "christmasEve", month: 11, date: 24 },
    { key: "christmas", month: 11, date: 25 }, { key: "boxingDay", month: 11, date: 26, in: ["CA", "GB", "IE", "AU", "NZ"] },
    { key: "newYearsEve", month: 11, date: 31 }
]

var MOONS = ["wolf", "snow", "worm", "pink", "flower", "strawberry", "buck", "sturgeon", "corn", "hunter", "beaver", "cold"]

// Equinoxes and solstices, after Meeus, "Astronomical Algorithms", chapter 27:
// a mean time for each, then the terms that move it. Good to about a minute.
var MEAN = {
    0: [2451623.80984, 365242.37404, 0.05169, -0.00411, -0.00057], 90: [2451716.56767, 365241.62603, 0.00325, 0.00888, -0.0003],
    180: [2451810.21715, 365242.01767, -0.11575, 0.00337, 0.00078], 270: [2451900.05952, 365242.74049, -0.06223, -0.00823, 0.00032]
}
var TERMS = [
    [485, 324.96, 1934.136], [203, 337.23, 32964.467], [199, 342.08, 20.186], [182, 27.85, 445267.112],
    [156, 73.14, 45036.886], [136, 171.52, 22518.443], [77, 222.54, 65928.934], [74, 296.72, 3034.906],
    [70, 243.58, 9037.513], [58, 119.81, 33718.147], [52, 297.17, 150.678], [50, 21.02, 2281.226],
    [45, 247.54, 29929.562], [44, 325.15, 31555.956], [29, 60.93, 4443.417], [18, 155.12, 67555.328],
    [17, 288.79, 4562.452], [16, 198.04, 62894.029], [14, 199.76, 31436.921], [12, 95.39, 14577.848],
    [12, 287.11, 31931.756], [12, 320.81, 34777.259], [9, 227.73, 1222.114], [8, 15.45, 16859.074]
]

// longitude: 0, 90, 180 or 270.
function solar(year, longitude) {
    var y = (year - 2000) / 1000, m = MEAN[longitude], day = 0
    for (var i = 4; i >= 0; i--) day = day * y + m[i]
    var T = (day - 2451545) / 36525, w = (35999.373 * T - 2.47) * Moon.RAD, sum = 0
    TERMS.forEach(function(t) { sum += t[0] * Math.cos((t[1] + t[2] * T) * Moon.RAD) })
    day += 0.00001 * sum / (1 + 0.0334 * Math.cos(w) + 0.0007 * Math.cos(2 * w))
    // 69 seconds: the gap between clock time and the time the formulas use.
    return (day - 2440587.5) * DAY - 69000
}

function startOfDay(ms) {
    var d = new Date(ms)
    return new Date(d.getFullYear(), d.getMonth(), d.getDate()).getTime()
}

// Whole days from one moment's date to another's, whatever the clocks did.
function daysUntil(now, ms) { return Math.round((startOfDay(ms) - startOfDay(now)) / DAY) }

function sabbats(year, south) {
    return WHEEL.map(function(point, i) {
        var solarOne = point.month === undefined
        return {
            kind: "sabbat", key: WHEEL[south ? (i + 4) % 8 : i].key, solar: solarOne, sun: point.sun,
            ms: solarOne ? solar(year, point.sun) : new Date(year, point.month, point.date).getTime()
        }
    })
}

// Each full moon's customary name goes by its month, but the one nearest the
// September equinox is the Harvest Moon, and a month's second is a Blue Moon.
function fullMoonKey(ms) {
    var d = new Date(ms), before = Moon.next(2, ms - 32 * DAY)
    while (Moon.next(2, before + DAY) < ms - DAY) before = Moon.next(2, before + DAY)
    var equinox = solar(d.getFullYear(), 180)
    if (Math.abs(ms - equinox) <= Moon.MONTH / 2 * DAY) return "harvest"
    if (new Date(before).getMonth() === d.getMonth() && before < ms - DAY) return "blue"
    return MOONS[d.getMonth()]
}

// Easter Sunday in the western churches, by the anonymous Gregorian rule.
function easter(year) {
    var a = year % 19, b = Math.floor(year / 100), c = year % 100, d = Math.floor(b / 4), e = b % 4
    var g = Math.floor((8 * b + 13) / 25), h = (19 * a + b - d - g + 15) % 30, i = Math.floor(c / 4), k = c % 4
    var l = (32 + 2 * e + 2 * i - h - k) % 7, m = Math.floor((a + 11 * h + 19 * l) / 433)
    var month = Math.floor((h + l - 7 * m + 90) / 25), day = (h + l - 7 * m + 33 * month + 19) % 32
    return new Date(year, month - 1, day)
}

function holidayDate(year, h) {
    if (h.easter !== undefined) {
        var sunday = easter(year)
        return new Date(year, sunday.getMonth(), sunday.getDate() + h.easter)
    }
    if (h.weekday === undefined) return new Date(year, h.month, h.date)
    if (h.nth > 0) return new Date(year, h.month, 1 + (h.weekday - new Date(year, h.month, 1).getDay() + 7) % 7 + 7 * (h.nth - 1))
    var last = new Date(year, h.before ? h.month : h.month + 1, h.before ? h.before - 1 : 0)
    return new Date(year, last.getMonth(), last.getDate() - (last.getDay() - h.weekday + 7) % 7)
}

function holidays(year, country) {
    return HOLIDAYS.filter(function(h) { return h.in ? h.in.indexOf(country) >= 0 : !h.not || h.not.indexOf(country) < 0 })
        .map(function(h) { return { kind: "holiday", key: h.key, ms: holidayDate(year, h).getTime() } })
}

// The solstices and equinoxes by their everyday names.
var SEASONS = ["season.spring", "season.summer", "season.autumn", "season.winter"]
function seasons(year, south) {
    return [0, 90, 180, 270].map(function(sun, i) {
        return { kind: "season", key: SEASONS[south ? (i + 2) % 4 : i], solar: true, sun: sun, ms: solar(year, sun) }
    })
}

// All days of a year but the moons. `show` is "calendar", "wheel" or "both".
function days(year, south, show, country) {
    var list = []
    if (show !== "calendar") {
        list = sabbats(year, south)
        FEASTS.forEach(function(f) { list.push({ kind: "feast", key: f.key, ms: new Date(year, f.month, f.date).getTime() }) })
    }
    if (show === "calendar") list = list.concat(seasons(year, south))
    if (show !== "wheel") list = list.concat(holidays(year, country))
    return list
}

// Those that count, over the lesser feasts and the moons.
function isMain(event) { return event.kind === "sabbat" || event.kind === "holiday" || event.kind === "season" }

// By day, and within one the main ones first.
var ORDER = ["holiday", "season", "sabbat", "feast", "full", "new"]
function inOrder(a, b) { return startOfDay(a.ms) - startOfDay(b.ms) || ORDER.indexOf(a.kind) - ORDER.indexOf(b.kind) || a.ms - b.ms }

// What there is from one moment up to another, by the day of the month.
function byDay(from, to, south, show, country) {
    var list = days(new Date(from).getFullYear(), south, show, country), found = {}
    for (var quarter = 0; quarter <= 2; quarter += 2)
        for (var at = Moon.next(quarter, from); at < to; at = Moon.next(quarter, at + DAY))
            list.push({ kind: quarter ? "full" : "new", key: quarter ? (south ? "full" : fullMoonKey(at)) : "new", ms: at })
    list.filter(function(e) { return e.ms >= from && e.ms < to }).sort(inOrder).forEach(function(e) {
        var day = new Date(e.ms).getDate()
        found[day] = (found[day] || []).concat([e])
    })
    return found
}

// The main day after or before one, as { kind, key, ms }.
function beside(event, by, south, show, country) {
    var year = new Date(event.ms).getFullYear(), list = []
    for (var y = year - 1; y <= year + 1; y++) list = list.concat(days(y, south, show, country).filter(isMain))
    list.sort(inOrder)
    var at = -1
    list.forEach(function(e, i) { if (e.key === event.key && startOfDay(e.ms) === startOfDay(event.ms)) at = i })
    if (at >= 0) return list[at + by]
    var later = list.filter(function(e) { return e.ms > event.ms }), earlier = list.filter(function(e) { return e.ms <= event.ms })
    return by > 0 ? later[0] : earlier[earlier.length - 1]
}

// Everything from today on, in order. The names of the full moons are northern,
// so the south gets a plain "full".
function upcoming(now, south, limit, show, country) {
    var today = startOfDay(now), year = new Date(now).getFullYear(), list = []
    for (var y = year; y <= year + 1; y++) list = list.concat(days(y, south, show || "wheel", country))
    for (var quarter = 0; quarter <= 2; quarter += 2) {
        var at = today
        for (var i = 0; i < 14; i++) {
            at = Moon.next(quarter, at)
            list.push({ kind: quarter ? "full" : "new", key: quarter ? (south ? "full" : fullMoonKey(at)) : "new", ms: at })
            at += DAY
        }
    }
    return list.filter(function(e) { return e.ms >= today }).sort(inOrder).slice(0, limit)
}

// The next of each of the eight, in the wheel's order.
function wheel(now, south) {
    var today = startOfDay(now), year = new Date(now).getFullYear()
    var next = sabbats(year + 1, south)
    return sabbats(year, south).map(function(s, i) { return s.ms >= today ? s : next[i] })
}

// The one of the eight last gone by.
function before(now, south) {
    var today = startOfDay(now), year = new Date(now).getFullYear()
    return sabbats(year - 1, south).concat(sabbats(year, south)).filter(function(s) { return s.ms < today })
        .reduce(function(a, b) { return b.ms > a.ms ? b : a })
}

function phaseKey(now) { return Moon.nameKey(now).replace("phase.", "") }
function litPercent(now) { return Math.round(Moon.illumination(now) * 100) }
function phase(now) { return Moon.phase(now) }
