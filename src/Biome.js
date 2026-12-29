.pragma library

// What grows by itself where a town is: the climate after Köppen, from twenty years
// of its weather, and the part of the world. A rough guide, not a botanist.

function sum(list) { return list.reduce(function(a, b) { return a + b }, 0) }

// Köppen's classes, as far as they matter here. warmth and rain are twelve monthly
// figures from January, in Celsius and millimetres.
function climate(warmth, rain, south) {
    if (!warmth || !rain || warmth.length !== 12 || rain.length !== 12) return ""
    var mean = sum(warmth) / 12, year = sum(rain)
    var hot = Math.max.apply(null, warmth), cold = Math.min.apply(null, warmth)
    var half = rain.filter(function(r, i) { return (i >= 3 && i <= 8) !== !!south }), other = rain.filter(function(r, i) { return (i >= 3 && i <= 8) === !!south })
    if (hot < 10) return "tundra"
    var share = year > 0 ? sum(half) / year : 0
    var need = 10 * (2 * mean + (share >= 0.7 ? 28 : share >= 0.3 ? 14 : 0))
    if (year < need) return (year < need / 2 ? "desert" : "steppe") + (mean >= 18 ? "Hot" : "Cold")
    if (cold >= 18) return Math.min.apply(null, rain) >= 60 ? "rainforest" : "savanna"
    if (warmth.filter(function(t) { return t >= 10 }).length < 4) return "boreal"
    var driest = Math.min.apply(null, half)
    if (cold > -3 && driest < 40 && driest < Math.max.apply(null, other) / 3) return "mediterranean"
    return cold > -3 ? "mild" : "continental"
}

function region(at) {
    var lat = at.latitude, lon = at.longitude
    if (lon < -154 && lat > 18 && lat < 23) return "hawaii"
    if (lon > 165 && lat < -33) return "newZealand"
    if (lon > 110 && lat < -10) return "australia"
    if (lon < -30) return lat > 13 || lon < -95 ? "northAmerica" : "southAmerica"
    if (lat > 36 && lon < (lat > 42 ? 60 : 45)) return "europe"
    if (lat <= 36 && lon < 52 && !(lat > 12 && lon > 35)) return "africa"
    return lon < 60 && lat <= 36 ? "arabia" : "asia"
}

// The tree, by the names TreeScene knows.
function tree(kind, at, warmth) {
    var where = region(at), lat = at.latitude, lon = at.longitude, cold = warmth ? Math.min.apply(null, warmth) : 0
    if (kind === "tundra") return "dwarfBirch"
    if (where === "hawaii") return "ohia"
    if (where === "newZealand") return lat > -39 ? "pohutukawa" : "southernBeech"
    if (where === "australia") return "gum"
    if (kind === "boreal") return where === "northAmerica" ? "whiteSpruce" : where === "southAmerica" ? "southernBeech" : "norwaySpruce"
    var dry = kind.indexOf("desert") === 0 || kind.indexOf("steppe") === 0
    if (where === "northAmerica") {
        if (kind === "desertHot") return lon < -109 && lon > -115 && lat > 26 && lat < 35.5 ? "saguaro" : "mesquite"
        if (kind === "rainforest" || kind === "savanna") return lat > 24 ? "cabbagePalm" : "kapok"
        if (lon < -115 && lat < 42 && (kind === "mediterranean" || kind === "steppeHot" || kind === "steppeCold") && cold > 5) return "coastLiveOak"
        if (kind === "steppeHot") return "mesquite"
        if (dry) return lon < -107 ? "juniper" : "cottonwood"
        if (lon < -115) return "douglasFir"
        if (kind === "continental") return lon < -96 ? "aspen" : "sugarMaple"
        return lat < 33 && cold > 8 ? "liveOak" : lon < -100 ? "cottonwood" : "whiteOak"
    }
    if (where === "southAmerica") {
        if (kind === "rainforest" || kind === "savanna") return "kapok"
        if (lat < -36) return "southernBeech"
        return dry ? "mesquite" : "jacaranda"
    }
    if (where === "africa" && lat < 30) return kind === "desertHot" && lat > 12 ? "datePalm" : kind === "rainforest" ? "kapok" : "umbrellaThorn"
    // Not up in the mountains, where it freezes.
    if ((where === "arabia" && (!warmth || cold > 8)) || kind === "desertHot") return "datePalm"
    if (kind === "mediterranean" || where === "africa" || (where === "europe" && dry)) return "stonePine"
    if (where === "europe") return kind === "continental" ? "silverBirch" : "englishOak"
    if (kind === "rainforest" || kind === "savanna") return "coconutPalm"
    if (dry) return kind === "desertCold" ? "juniper" : "elm"
    return lon > 100 && kind === "mild" ? "cherry" : lon > 100 ? "silverBirch" : "elm"
}

// A twelfth of the year is a month here; the middle of each is where its figure holds.
function between(months, at) {
    var from = (at + 11.5) % 12, i = Math.floor(from), k = from - i
    return months[i] * (1 - k) + months[(i + 1) % 12] * k
}

// The year's progress by the seasons, 0 to 12 as in the north. The town's own frosts
// say when: leaves are out by the last one, and turned by the first.
function season(day, climate, south) {
    var shift = south ? 182.5 : 0, at = (day + shift) % 365
    if (climate.lastFrost === undefined) return at / 365 * 12
    var spring = Math.max(50, Math.min(165, (climate.lastFrost + shift) % 365)), autumn = Math.max(235, Math.min(345, (climate.firstFrost + shift) % 365))
    var marks = [[0, 0], [spring, 3.5], [autumn, 9.75], [365, 12]]
    for (var i = 1; i < 4; i++) if (at <= marks[i][0]) {
        var a = marks[i - 1], b = marks[i]
        return a[1] + (b[1] - a[1]) * (at - a[0]) / (b[0] - a[0])
    }
    return 0
}

// How likely snow is to lie, 0 to 1, in a month as warm as this.
function snow(warm) { return Math.max(0, Math.min(1, (2.5 - warm) / 8)) }
// How green the ground is after a month's rain; the heat dries it out.
function lush(rain, warm) { return Math.max(0, Math.min(1, (rain - 12) / (30 + 3 * Math.max(0, warm)))) }

// What a weather code looks like, 0 to 1 each. No code is a fair day.
function sky(code) {
    var is = function(cloud, gloom, rain, snow, fog) { return { cloud: cloud, gloom: gloom, rain: rain, snow: snow, fog: fog || 0 } }
    if (code === undefined) return is(0.25, 0, 0, 0)
    if (code <= 3) return is([0.05, 0.2, 0.5, 0.95][code], 0, 0, 0)
    if (code === 45 || code === 48) return is(0.6, 0, 0, 0, 0.75)
    if (code >= 95) return is(1, 1, 0.9, 0)
    var hard = { 53: 0.2, 55: 0.3, 57: 0.3, 63: 0.65, 65: 1, 67: 0.9, 73: 0.6, 75: 1, 77: 0.3, 81: 0.7, 82: 1, 86: 1 }[code]
    if (code >= 51 && code <= 57) return is(1, 0.15, hard || 0.14, 0)
    if ((code >= 71 && code <= 77) || code === 85 || code === 86) return is(1, 0.1, 0, hard || 0.35)
    if (code >= 80) return is(0.8, 0.35, hard || 0.45, 0)
    return is(1, 0.4, hard || 0.4, 0)
}

// How much snow lies: by its depth in metres where the forecast says, or else by the
// warmth of the hour and how usual snow is in the month.
function lying(hour, falling, usual) {
    if (hour.snow !== undefined) return hour.snow < 0.003 ? falling * 0.35 : Math.min(1, 0.4 + hour.snow * 12)
    if (falling > 0) return 0.5 + falling * 0.4
    return hour.temperature === undefined || hour.temperature <= 2 ? usual : 0
}
