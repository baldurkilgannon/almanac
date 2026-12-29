.pragma library
.import "Biome.js" as Biome

// What does well in a town's climate. Vegetables by the days between frosts and the
// warmth of its hottest month (mean, Celsius), the favorites first; fruit and shrubs by the hardiness
// zone. Broad ranges as seed packets and extension services give them.
var WARM = {
    tomato: [80, 17, 30], pepper: [85, 19, 32], aubergine: [85, 20, 33], basil: [60, 17, 32], cucumber: [60, 17, 31], squash: [60, 16, 31],
    pumpkin: [110, 17, 29], melon: [90, 20, 34], okra: [65, 22, 36], corn: [80, 17, 31], bean: [60, 15, 29], sunflower: [80, 16, 33]
}
// These like it cool: how many months of 7 to 19 degrees each wants.
var COOL = { pea: 2, lettuce: 2, potato: 3, kale: 3, carrot: 3, beet: 2, spinach: 2, onion: 4, broccoli: 3, cabbage: 3, garlic: 4, chard: 3, radish: 1, parsley: 3 }
// zones from and to; hottest month from and to; dry: 1 likes a dry summer, -1 wants rain.
var LASTING = {
    apple: [3, 8, 15, 26, 0], pear: [4, 8, 16, 27, 0], peach: [5, 8, 20, 29, 0], raspberry: [3, 8, 14, 25, -1], strawberry: [3, 9, 14, 29, 0], blueberry: [3, 9, 15, 28, -1],
    grape: [5, 9, 18, 30, 1], fig: [7, 10, 20, 33, 1], olive: [8, 10, 20, 33, 1], citrus: [9, 11, 20, 33, 0], avocado: [9, 11, 20, 29, 0], banana: [10, 13, 24, 32, -1], mango: [10, 13, 24, 34, 0],
    rhubarb: [3, 7, 13, 23, 0], asparagus: [3, 8, 16, 27, 0], lavender: [5, 9, 16, 30, 1], rosemary: [8, 10, 16, 32, 1], pomegranate: [8, 11, 23, 35, 1], pricklyPear: [5, 11, 22, 36, 1]
}
// Wild plants that suit a garden, by the tree that grows round the town (Biome.tree).
var EAST = ["coneflower", "butterflyWeed", "blackEyedSusan", "newEnglandAster", "beeBalm", "serviceberry"], DESERT = ["desertMarigold", "parryPenstemon", "brittlebush", "chuparosa", "agave"]
var NORTH = ["foxglove", "oxeyeDaisy", "fieldScabious", "primrose", "hawthorn", "hazel"], TROPIC = ["heliconia", "lantana", "passionFlower", "firebush"]
var NATIVES = {
    whiteOak: EAST, sugarMaple: EAST, aspen: ["fireweed", "blanketFlower", "wildBergamot", "serviceberry", "redOsier"], cottonwood: ["blanketFlower", "littleBluestem", "prairieConeflower", "rockyPenstemon", "wildBergamot"],
    liveOak: ["coralHoneysuckle", "beautyberry", "muhlyGrass", "butterflyWeed", "blackEyedSusan"], cabbagePalm: ["firebush", "coralHoneysuckle", "beautyberry", "muhlyGrass", "coontie"],
    saguaro: DESERT, mesquite: DESERT, juniper: ["rockyPenstemon", "blanketFlower", "desertMarigold", "rabbitbrush", "agave"], coastLiveOak: ["californiaPoppy", "ceanothus", "clevelandSage", "toyon", "manzanita"],
    douglasFir: ["redCurrant", "oregonGrape", "salal", "swordFern", "camas"], whiteSpruce: ["fireweed", "lingonberry", "redOsier", "wildRose"], norwaySpruce: ["fireweed", "lingonberry", "bellflower", "wildRose"], dwarfBirch: ["fireweed", "lingonberry", "arcticPoppy"],
    englishOak: NORTH, silverBirch: ["oxeyeDaisy", "fieldScabious", "bellflower", "wildRose", "hazel"], stonePine: ["lavender", "rosemary", "thyme", "rockrose", "strawberryTree"],
    gum: ["kangarooPaw", "bottlebrush", "grevillea", "lillyPilly", "paperDaisy"], pohutukawa: ["harakeke", "hebe", "kowhai", "tiKouka"], ohia: ["kokio", "naupaka", "aalii"],
    cherry: ["hydrangea", "camellia", "japaneseMaple", "toadLily", "azalea"], elm: ["peony", "siberianIris", "daylily"], umbrellaThorn: ["agapanthus", "redHotPoker", "aloe", "leonotis"],
    coconutPalm: ["ixora", "hibiscus", "jasmine", "torchGinger"], kapok: TROPIC, jacaranda: ["passionFlower", "lantana", "ceibo", "salvia"],
    southernBeech: ["fuchsia", "escallonia", "gunnera"], datePalm: ["desertRose", "caper", "aloe"]
}
// The same tree stands for other wild plants on another continent.
var ELSEWHERE = {
    southAmerica: { mesquite: ["pricklyPear", "passionFlower", "salvia"] }, newZealand: { southernBeech: ["harakeke", "hebe", "kowhai", "tiKouka"] },
    africa: { kapok: ["spiderPlant", "hibiscus", "jasmine"] }, asia: { juniper: ["tulip", "siberianIris", "wildRose"], silverBirch: ["peony", "siberianIris", "daylily", "azalea"] }
}
function natives(tree, place) {
    if (tree === "dwarfBirch" && place.latitude < 0) return []
    return (ELSEWHERE[Biome.region(place)] || {})[tree] || NATIVES[tree] || []
}

function has(list) { return !!list && list.length === 12 }
// Days without frost in the usual year.
function season(climate) {
    if (climate.lastFrost === undefined || climate.firstFrost === undefined) return 365
    return (climate.firstFrost - climate.lastFrost + 365) % 365
}
// { vegetables, lasting, natives }, best first: { key, why }.
function here(climate, place) {
    var none = { vegetables: [], lasting: [], natives: [] }
    if (!climate || !has(climate.warmth) || !has(climate.rain)) return none
    var south = place.latitude < 0, warmth = climate.warmth, hot = Math.max.apply(null, warmth), days = season(climate)
    var kind = Biome.climate(warmth, climate.rain, south), tree = Biome.tree(kind, place, warmth)
    var dry = kind === "mediterranean" || kind.indexOf("steppe") === 0 || kind.indexOf("desert") === 0
    var mild = warmth.filter(function(t) { return t >= 7 && t <= 19 }).length
    var warm = Object.keys(WARM).filter(function(key) { var c = WARM[key]; return days >= c[0] && hot >= c[1] && hot <= c[2] })
        .map(function(key) { var c = WARM[key]; return { key: key, why: days < c[0] + 45 ? "headStart" : "summer", score: Math.min(hot - c[1], c[2] - hot, 2) } })
    var cool = Object.keys(COOL).filter(function(key) { return mild >= COOL[key] })
        .map(function(key) { return { key: key, why: hot <= 20 ? "allSummer" : days === 365 ? "coolMonths" : "springAutumn", score: Math.min(mild - COOL[key], 1) } })
    var best = function(list, most) { list.forEach(function(one, i) { one.at = i }); return list.sort(function(a, b) { return b.score - a.score || a.at - b.at }).slice(0, most) }
    var zone = parseInt(climate.zone) || 0
    var lasting = Object.keys(LASTING).filter(function(key) { var c = LASTING[key]; return zone >= c[0] && zone <= c[1] && hot >= c[2] && hot <= c[3] && !(c[4] < 0 && dry) })
        .map(function(key) { var c = LASTING[key]; return { key: key, why: "zone", score: Math.min(zone - c[0], c[1] - zone, 2) + (c[4] > 0 ? (dry ? 3 : -1.5) : 0) - Math.abs(hot - (c[2] + c[3]) / 2) / 6 } })
    var wild = natives(tree, place).map(function(key) { return { key: key, why: "native" } })
    // One that is wild here needn't be listed twice.
    return { vegetables: best(warm, 7).concat(best(cool, 14 - Math.min(warm.length, 7))), lasting: best(lasting.filter(function(l) { return !wild.some(function(w) { return w.key === l.key }) }), 8), natives: wild }
}

// How much water: 1 likes it dry, 3 is thirsty; 2 for any other.
var NEEDS = {
    tomato: 3, cucumber: 3, squash: 3, pumpkin: 3, melon: 3, aubergine: 3, lettuce: 3, spinach: 3, corn: 3, broccoli: 3, cabbage: 3, garlic: 1, sunflower: 2,
    strawberry: 3, blueberry: 3, raspberry: 3, banana: 3, lavender: 1, rosemary: 1, thyme: 1, olive: 1, fig: 1, pomegranate: 1, pricklyPear: 1, agave: 1, aloe: 1,
    mint: 3, fern: 3, peaceLily: 3, hydrangea: 3, swordFern: 3, succulent: 1, cactus: 1, snakePlant: 1, sage: 1, desertMarigold: 1, brittlebush: 1, ceanothus: 1, californiaPoppy: 1, rockrose: 1
}
function need(key) { return NEEDS[key] || 2 }
