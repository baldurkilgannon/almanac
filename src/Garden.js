.pragma library

// What to do in the garden when, counted in weeks from the average last frost
// of spring (L) and first frost of autumn (F), as seed packets and extension
// services give it. [from what, first week, last week].

var CROPS = [
    { key: "tomato", wiki: "Tomato", part: "fruit", start: ["L", -8, -6], plant: ["L", 1, 4] },
    { key: "pepper", wiki: "Bell pepper", part: "fruit", start: ["L", -10, -8], plant: ["L", 2, 5] },
    { key: "aubergine", wiki: "Eggplant", part: "fruit", start: ["L", -10, -8], plant: ["L", 2, 5] },
    { key: "basil", wiki: "Basil", part: "leaf", start: ["L", -6, -4], plant: ["L", 1, 4] },
    { key: "cucumber", wiki: "Cucumber", part: "fruit", sow: ["L", 1, 5] },
    { key: "squash", wiki: "Cucurbita", part: "fruit", sow: ["L", 1, 5] },
    { key: "pumpkin", wiki: "Pumpkin", part: "fruit", sow: ["L", 1, 5] },
    { key: "melon", wiki: "Melon", part: "fruit", sow: ["L", 2, 5] },
    { key: "okra", wiki: "Okra", part: "fruit", sow: ["L", 2, 7] },
    { key: "corn", wiki: "Sweet corn", part: "fruit", sow: ["L", 0, 5] },
    { key: "bean", wiki: "Phaseolus vulgaris", part: "fruit", sow: ["L", 1, 8] },
    { key: "sunflower", wiki: "Common sunflower", part: "fruit", sow: ["L", 0, 6] },
    { key: "pea", wiki: "Pea", part: "fruit", sow: ["L", -6, -2], autumn: ["F", -12, -9] },
    { key: "lettuce", wiki: "Lettuce", part: "leaf", sow: ["L", -5, 2], autumn: ["F", -10, -6] },
    { key: "spinach", wiki: "Spinach", part: "leaf", sow: ["L", -6, -2], autumn: ["F", -8, -5] },
    { key: "kale", wiki: "Kale", part: "leaf", sow: ["L", -5, 0], autumn: ["F", -12, -8] },
    { key: "chard", wiki: "Chard", part: "leaf", sow: ["L", -3, 4], autumn: ["F", -10, -7] },
    { key: "parsley", wiki: "Parsley", part: "leaf", sow: ["L", -4, 2] },
    { key: "cabbage", wiki: "Cabbage", part: "leaf", start: ["L", -10, -8], plant: ["L", -4, -1] },
    { key: "broccoli", wiki: "Broccoli", part: "leaf", start: ["L", -10, -8], plant: ["L", -4, -1], autumn: ["F", -14, -11] },
    { key: "carrot", wiki: "Carrot", part: "root", sow: ["L", -4, 6], autumn: ["F", -12, -9] },
    { key: "beet", wiki: "Beetroot", part: "root", sow: ["L", -4, 6], autumn: ["F", -10, -7] },
    { key: "radish", wiki: "Radish", part: "root", sow: ["L", -5, 3], autumn: ["F", -8, -4] },
    { key: "onion", wiki: "Onion", part: "root", plant: ["L", -6, -2] },
    { key: "potato", wiki: "Potato", part: "root", plant: ["L", -3, 2] },
    { key: "garlic", wiki: "Garlic", part: "root", plant: ["F", -2, 4] }
]

var DAY = 86400000

function dateOf(year, dayOfYear) { return new Date(year, 0, dayOfYear) }

// Every job open at `now`, soonest to close first, then those opening within
// `ahead` days. { key, part, job: start | sow | plant, from, to, open }
function jobs(now, climate, ahead) {
    if (!climate || !climate.lastFrost || !climate.firstFrost) return []
    var today = new Date(now), list = []
    today = new Date(today.getFullYear(), today.getMonth(), today.getDate())
    CROPS.forEach(function(crop) {
        ["start", "sow", "plant", "autumn"].forEach(function(job) {
            var when = crop[job]
            if (!when) return
            // A window can reach over New Year from either side.
            for (var y = today.getFullYear() - 1; y <= today.getFullYear() + 1; y++) {
                var frost = dateOf(y, when[0] === "L" ? climate.lastFrost : climate.firstFrost)
                var from = new Date(frost.getFullYear(), frost.getMonth(), frost.getDate() + when[1] * 7)
                var to = new Date(frost.getFullYear(), frost.getMonth(), frost.getDate() + when[2] * 7)
                if (to < today || from - today > ahead * DAY) continue
                list.push({ key: crop.key, part: crop.part, job: job === "autumn" ? "sow" : job,
                    from: from.getTime(), to: to.getTime(), open: from <= today })
            }
        })
    })
    return list.sort(function(a, b) { return a.open !== b.open ? (a.open ? -1 : 1) : a.open ? a.to - b.to : a.from - b.from })
}

// The old rule: crops that fruit above ground while the Moon grows, roots while
// it shrinks, and weeding, not planting, in the last quarter. phase: 0 to 1.
function moonRule(phase) { return phase < 0.5 ? "above" : phase < 0.75 ? "roots" : "rest" }

// Water signs were held to be fertile, fire signs and Gemini and Aquarius barren.
function moonSign(sign) {
    if (["cancer", "scorpio", "pisces"].indexOf(sign) !== -1) return "fertile"
    if (["aries", "leo", "sagittarius", "gemini", "aquarius"].indexOf(sign) !== -1) return "barren"
    return ""
}

// Open-Meteo's (WMO's) weather codes, down to the pictures there are.
function picture(code, dark) {
    if (code <= 1) return dark ? "night" : "sun"
    if (code === 2) return dark ? "nightpartly" : "partly"
    if (code === 3) return "cloud"
    if (code <= 48) return "fog"
    if (code >= 95) return "storm"
    if ((code >= 71 && code <= 77) || code === 85 || code === 86) return "snow"
    return "rain"
}

function degrees(celsius, imperial) { return Math.round(imperial ? celsius * 9 / 5 + 32 : celsius) || 0 }
