.pragma library

var HOUR = 3600000

// Where each US state puts its hunting and fishing rules.
var AGENCIES = {
    "Alabama": "https://www.outdooralabama.com",
    "Alaska": "https://www.adfg.alaska.gov",
    "Arizona": "https://www.azgfd.com",
    "Arkansas": "https://www.agfc.com",
    "California": "https://wildlife.ca.gov",
    "Colorado": "https://cpw.state.co.us",
    "Connecticut": "https://portal.ct.gov/deep",
    "Delaware": "https://dnrec.delaware.gov/fish-wildlife/",
    "Florida": "https://myfwc.com",
    "Georgia": "https://georgiawildlife.com",
    "Hawaii": "https://dlnr.hawaii.gov",
    "Idaho": "https://idfg.idaho.gov",
    "Illinois": "https://dnr.illinois.gov",
    "Indiana": "https://www.in.gov/dnr/fish-and-wildlife/",
    "Iowa": "https://www.iowadnr.gov",
    "Kansas": "https://ksoutdoors.gov",
    "Kentucky": "https://fw.ky.gov",
    "Louisiana": "https://www.wlf.louisiana.gov",
    "Maine": "https://www.maine.gov/ifw/",
    "Maryland": "https://dnr.maryland.gov",
    "Massachusetts": "https://www.mass.gov/orgs/division-of-fisheries-and-wildlife",
    "Michigan": "https://www.michigan.gov/dnr",
    "Minnesota": "https://www.dnr.state.mn.us",
    "Mississippi": "https://www.mdwfp.com",
    "Missouri": "https://mdc.mo.gov",
    "Montana": "https://fwp.mt.gov",
    "Nebraska": "https://outdoornebraska.gov",
    "Nevada": "https://www.ndow.org",
    "New Hampshire": "https://www.wildlife.nh.gov",
    "New Jersey": "https://dep.nj.gov/njfw/",
    "New Mexico": "https://wildlife.dgf.nm.gov",
    "New York": "https://dec.ny.gov",
    "North Carolina": "https://www.ncwildlife.gov",
    "North Dakota": "https://gf.nd.gov",
    "Ohio": "https://ohiodnr.gov",
    "Oklahoma": "https://www.wildlifedepartment.com",
    "Oregon": "https://www.dfw.state.or.us",
    "Pennsylvania": "https://www.pa.gov/agencies/pgc.html",
    "Rhode Island": "https://dem.ri.gov",
    "South Carolina": "https://www.dnr.sc.gov",
    "South Dakota": "https://gfp.sd.gov",
    "Tennessee": "https://www.tn.gov/twra.html",
    "Texas": "https://tpwd.texas.gov",
    "Utah": "https://wildlife.utah.gov",
    "Vermont": "https://vtfishandwildlife.com",
    "Virginia": "https://dwr.virginia.gov",
    "Washington": "https://wdfw.wa.gov",
    "West Virginia": "https://wvdnr.gov",
    "Wisconsin": "https://dnr.wisconsin.gov",
    "Wyoming": "https://wgfd.wyo.gov"
}
// Pennsylvania keeps fishing apart.
function agency(place, fishing) {
    if (!place || place.country !== "US") return ""
    var state = String(place.region || "").split(",")[0].trim()
    return fishing && state === "Pennsylvania" ? "https://www.pa.gov/agencies/fishandboat.html" : AGENCIES[state] || ""
}

// Whether the garden wants water, and when. `day` has the sun's times and `hours`
// that day's weather, both by the town's clock; rain is in millimetres and may be missing.
// About 25 mm a week, rain and can together, is the usual rule of thumb.
function watering(day, hours, high, before, today, tomorrow) {
    var known = isFinite(before) && isFinite(today) && isFinite(tomorrow)
    var soon = (today || 0) + (tomorrow || 0), week = known ? before + soon : NaN
    var state = high < 4 ? "frozen" : soon >= 10 ? "rain" : week >= 25 ? "enough" : high < 12 ? "cool" : "water"
    var hot = hours.filter(function(h) { return h.time > day.rise && h.temperature >= 25 })[0]
    var last = Math.min(day.rise + 3.5 * HOUR, hot ? hot.time : Infinity)
    var best = { from: day.rise - HOUR / 2, to: Math.max(day.rise + HOUR, last) }
    var second = { from: day.set - 2.5 * HOUR, to: day.set - HOUR }
    var heat = { from: Math.max(best.to, day.noon - 2 * HOUR), to: Math.min(second.from, day.noon + 3 * HOUR) }
    return {
        state: state, short: known ? Math.max(0, 25 - week) : NaN,
        best: best, second: second, avoid: high >= 18 && heat.to > heat.from ? heat : null
    }
}

// Other jobs for the same day, each at the hours that suit it.
// `low` is the coming night's lowest and `growing` false in the frosty part of the year.
function chores(day, hours, high, low, growing, sow, plant) {
    var list = [], wet = hours.filter(function(h) { return h.time > day.rise && h.time < day.set && h.chance >= 50 })
    function add(key, from, to) { list.push({ key: key, from: from, to: to }) }
    var mild = high >= 8, dry = wet.length === 0
    // In the dead of winter there is nothing out that needs a cover.
    var tender = growing || sow.length > 0 || plant.length > 0
    if (growing && mild) add("harvest", day.rise, day.rise + 2 * HOUR)
    if (tender && hours.some(function(h) { return h.time > day.rise - 3 * HOUR && h.time <= day.rise + HOUR && h.temperature <= 0 }) && high > 2)
        add("uncover", day.rise + 1.5 * HOUR, day.rise + 3 * HOUR)
    if (mild && dry) add("prune", day.rise + 3 * HOUR, day.noon)
    if (sow.length && high > 4) add("sow", day.rise + 2.5 * HOUR, day.noon)
    if (mild && dry) add("hoe", day.noon, day.noon + 2.5 * HOUR)
    if (high >= 24) add("shade", day.noon - 2 * HOUR, day.noon + 4 * HOUR)
    if (!mild) add("indoors", day.noon - 2 * HOUR, day.noon + 2 * HOUR)
    if (plant.length && high > 4) add("plant", day.set - 3.5 * HOUR, day.set - HOUR)
    if (tender && low <= 2 && high > 2) add("cover", day.set - 1.5 * HOUR, day.set)
    if (growing && high >= 12 && (!dry || low >= 10)) add("slugs", day.set, day.set + HOUR)
    if (wet.length && high > 4 && wet[0].time > day.rise + HOUR) add("beforeRain", Math.max(day.rise, wet[0].time - 3 * HOUR), wet[0].time)
    return list.sort(function(a, b) { return a.from - b.from })
}

// The first row each stretch of time fits in without touching another.
function rows(bands) {
    var ends = []
    return bands.map(function(band) {
        var row = 0
        while (ends[row] > band.from) row++
        ends[row] = band.to
        return Object.assign({ row: row }, band)
    })
}

// How the air pressure moves over the six hours round a time, in hPa; NaN if not known.
function pressure(hours, at) {
    function near(time) { return hours.filter(function(h) { return h.pressure !== undefined && Math.abs(h.time - time) <= HOUR / 2 })[0] }
    var a = near(at - 3 * HOUR) || near(at), b = near(at + 3 * HOUR)
    return a && b ? b.pressure - a.pressure : NaN
}

// The water's height between a high and a low, which it follows much like a cosine.
function height(tides, ms) {
    for (var i = 1; i < tides.length; i++) if (tides[i - 1].time <= ms && ms <= tides[i].time) {
        var a = tides[i - 1], b = tides[i]
        return (a.height + b.height) / 2 + (a.height - b.height) / 2 * Math.cos(Math.PI * (ms - a.time) / (b.time - a.time))
    }
    return NaN
}
