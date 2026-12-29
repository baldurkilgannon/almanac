.pragma library
.import "Tarot.js" as Tarot

// Which card a day gets, exactly as the tarot plugin deals them, so that the bar and
// this window show the same one. The deck is shuffled afresh every 78 days and dealt one
// a day, so every card comes up before any repeats. The date alone decides it.

function dayNumber(date) { return Math.round(Date.UTC(date.getFullYear(), date.getMonth(), date.getDate()) / 86400000) }

// mulberry32: a small seeded random number generator.
function random(seed) {
    var a = seed | 0
    return function() {
        a = (a + 0x6D2B79F5) | 0
        var t = Math.imul(a ^ (a >>> 15), 1 | a)
        t = (t + Math.imul(t ^ (t >>> 7), 61 | t)) ^ t
        return ((t ^ (t >>> 14)) >>> 0) / 4294967296
    }
}
function shuffled(cycle) {
    var next = random(cycle * 7919 + 91), order = []
    for (var i = 0; i < 78; i++) order.push(i)
    for (i = 77; i > 0; i--) {
        var j = Math.floor(next() * (i + 1)), held = order[i]
        order[i] = order[j]
        order[j] = held
    }
    return order
}
// { index, id, reversed }: its place in the deck, and whether it came up upside down.
function draw(day) {
    var cycle = Math.floor(day / 78), order = shuffled(cycle)
    // Not the same card on the last day of one shuffle and the first of the next.
    if (order[0] === shuffled(cycle - 1)[77]) order = [order[1], order[0]].concat(order.slice(2))
    var index = order[day - cycle * 78]
    return { index: index, id: Tarot.ids()[index], reversed: random(day * 104729 + 22)() < 0.3 }
}
