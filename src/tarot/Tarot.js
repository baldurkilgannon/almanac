.pragma library

// The cards' ids, in the order every deck lists them, and what the Golden Dawn
// matched each with: a planet, a sign or an element for the major arcana, an
// element for aces and courts, and a decan (a planet in a sign) for the rest.

var SUITS = ["wands", "cups", "swords", "pentacles"]
var ELEMENT = { wands: "fire", cups: "water", swords: "air", pentacles: "earth" }
var MAJORS = [
    { element: "air" }, { planet: "mercury" }, { planet: "moon" }, { planet: "venus" }, { sign: "aries" }, { sign: "taurus" },
    { sign: "gemini" }, { sign: "cancer" }, { sign: "leo" }, { sign: "virgo" }, { planet: "jupiter" }, { sign: "libra" },
    { element: "water" }, { sign: "scorpio" }, { sign: "sagittarius" }, { sign: "capricorn" }, { planet: "mars" },
    { sign: "aquarius" }, { sign: "pisces" }, { planet: "sun" }, { element: "fire" }, { planet: "saturn" }
]
var ARTICLES = ["The Fool", "The Magician", "The High Priestess", "The Empress", "The Emperor", "The Hierophant", "The Lovers",
    "The Chariot", "Strength", "The Hermit", "Wheel of Fortune", "Justice", "The Hanged Man", "Death", "Temperance", "The Devil",
    "The Tower", "The Star", "The Moon", "The Sun", "Judgement", "The World"]
var RANKS = ["Ace", "Two", "Three", "Four", "Five", "Six", "Seven", "Eight", "Nine", "Ten", "Page", "Knight", "Queen", "King"]
var SIGNS = ["aries", "taurus", "gemini", "cancer", "leo", "virgo", "libra", "scorpio", "sagittarius", "capricorn", "aquarius", "pisces"]
// The planets rule the 36 decans in this order, over and over, from Aries on.
var DECANS = ["mars", "sun", "venus", "mercury", "moon", "saturn", "jupiter"]
// Where in the zodiac each suit's 2 to 4, 5 to 7 and 8 to 10 fall.
var PLACES = { wands: [0, 4, 8], pentacles: [9, 1, 5], swords: [6, 10, 2], cups: [3, 7, 11] }

function two(n) { return (n < 10 ? "0" : "") + n }
function ids() {
    var all = []
    for (var i = 0; i < 22; i++) all.push("major-" + two(i))
    SUITS.forEach(function(suit) { for (var n = 1; n <= 14; n++) all.push(suit + "-" + two(n)) })
    return all
}
function parts(id) {
    var at = id.lastIndexOf("-")
    return { suit: id.slice(0, at), number: Number(id.slice(at + 1)) }
}
function matches(id) {
    var card = parts(id)
    if (card.suit === "major") return MAJORS[card.number]
    if (card.number === 1 || card.number > 10) return { element: ELEMENT[card.suit] }
    var sign = PLACES[card.suit][Math.floor((card.number - 2) / 3)]
    return { planet: DECANS[(sign * 3 + (card.number - 2) % 3) % 7], sign: SIGNS[sign] }
}
// The card's article in the English Wikipedia.
function article(id) {
    var card = parts(id)
    // The Ace of Wands has none of its own.
    if (id === "wands-01") return "Suit of wands"
    return card.suit === "major" ? ARTICLES[card.number] + " (tarot card)"
        : RANKS[card.number - 1] + " of " + (card.suit === "pentacles" ? "Coins" : card.suit[0].toUpperCase() + card.suit.slice(1))
}
