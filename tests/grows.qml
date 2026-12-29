import QtQml
import "qrc:/Grows.js" as Grows
import "qrc:/Biome.js" as Biome

// Towns and what should, and should not, be suggested there. Answers "" if all is well.
QtObject { function check(names) {
    const east = { warmth: [1,3,7,13,18,24,26,25,21,15,9,4], rain: [78,74,99,82,96,87,108,88,102,87,79,95], zone: "7b", lastFrost: 95, firstFrost: 310 }
    const london = { warmth: [5,6,8,10,13,16,19,19,16,12,8,6], rain: [59,45,39,42,46,47,46,53,50,65,67,57], zone: "9a", lastFrost: 100, firstFrost: 320 }
    const phoenix = { warmth: [14,16,19,23,28,33,35,34,32,25,18,13], rain: [22,22,21,6,3,1,23,24,15,14,14,19], zone: "9b" }
    const fairbanks = { warmth: [-22,-19,-12,1,9.7,16,17,14,7,-4,-16,-20], rain: [15,11,6,8,15,35,55,48,28,21,17,16], zone: "2b", lastFrost: 135, firstFrost: 250 }
    const sydney = { warmth: [23,23,22,19,16,14,13,14,17,19,20,22], rain: [91,131,117,114,101,142,80,75,63,68,91,73], zone: "10b" }
    const at = (latitude, longitude) => ({ latitude, longitude })
    const keys = (climate, place) => { const h = Grows.here(climate, place); return h.vegetables.concat(h.lasting, h.natives).map(g => g.key) }
    const want = (name, list, yes, no) => { for (const k of yes) if (!list.includes(k)) return name + " lacks " + k + ": " + list; for (const k of no) if (list.includes(k)) return name + " has " + k; return "" }
    return want("Baltimore", keys(east, at(39.3, -76.6)), ["tomato", "blueberry", "coneflower"], ["mango", "olive", "saguaro"])
        || want("London", keys(london, at(51.5, -0.1)), ["pea", "potato", "foxglove"], ["okra", "melon", "citrus", "avocado"])
        || want("Phoenix", keys(phoenix, at(33.4, -112.1)), ["okra", "desertMarigold"], ["blueberry", "apple", "raspberry", "tomato"])
        || want("Fairbanks", keys(fairbanks, at(64.8, -147.7)), ["fireweed"], ["melon", "okra", "fig", "apple"])
        || want("Sydney", keys(sydney, at(-33.9, 151.2)), ["citrus", "grevillea"], ["apple", "rhubarb"])
        || (Grows.natives("mesquite", at(-28, -66)).includes("brittlebush") || Grows.natives("juniper", at(45, 85)).includes("rabbitbrush") ? "a continent off" : "")
        || (Biome.tree("continental", at(55.8, 49.1), [-11, -10, -4, 6, 14, 18, 20, 18, 12, 5, -3, -9]) === "datePalm" || Biome.tree("desertHot", at(24.7, 46.7), [14, 17, 21, 27, 33, 35, 36, 36, 33, 28, 21, 16]) !== "datePalm" ? "Kazan or Riyadh" : "")
        || (keys({}, at(0, 0)).length || keys(null, at(0, 0)).length ? "nothing known" : "")
        || Object.keys(Grows.LASTING).concat(...Object.values(Grows.NATIVES), ...Object.values(Grows.ELSEWHERE).map(o => [].concat(...Object.values(o)))).filter(k => !names.includes("        " + k + ": qsTr(") && !names.includes(" " + k + ": qsTr(")).join(" ")
} }
