import QtQuick

// What it is said to mean when one person's planet stands at an angle to the
// other's: easy or hard, whichever of the two owns which.
QtObject {
    readonly property var texts: ({
        "Sun-Moon": { easy: qsTr("One of you is what the other needs to feel at home. This is the classic sign of a lasting couple."), hard: qsTr("What one of you wants to do and what the other needs to feel safe often clash. It binds, and it takes patience.") },
        "Sun-Sun": { easy: qsTr("You recognize each other. You want similar things from life, or things that fit together."), hard: qsTr("Two strong wills with different plans. You keep each other awake, and neither gives way easily.") },
        "Moon-Moon": { easy: qsTr("Your moods keep the same time. Ordinary days together are easy."), hard: qsTr("You wind down in different ways, so tired evenings are where it rubs. Say what you need out loud.") },
        "Venus-Mars": { easy: qsTr("Attraction, plain and simple. One makes a move and the other likes it."), hard: qsTr("Strong attraction with sharp edges. The timing is often off, and that is part of the pull.") },
        "Venus-Venus": { easy: qsTr("You like the same things, and show love in ways the other notices."), hard: qsTr("You show love differently. What one means as a gift, the other may not even see.") },
        "Mars-Mars": { easy: qsTr("You work at the same speed and get a lot done together."), hard: qsTr("Two engines in one car. Good for a contest, hard on a shared kitchen.") },
        "Moon-Venus": { easy: qsTr("Tenderness comes easily. You are kind to each other without having to think about it."), hard: qsTr("The affection is real, but it often arrives when the other needed something else.") },
        "Sun-Venus": { easy: qsTr("You simply enjoy each other's company. One admires, and the other shines."), hard: qsTr("Charm, and some vanity. One of you may give more compliments than come back.") },
        "Sun-Mars": { easy: qsTr("You spur each other on. Things happen when you are both in the room."), hard: qsTr("You get under each other's skin. Exciting on good days, a contest on bad ones.") },
        "Moon-Mars": { easy: qsTr("One acts and the other feels looked after. There is warmth and some heat."), hard: qsTr("One pushes where the other is tender. Tempers flare fast here, so slow down.") },
        "Mercury-Mercury": { easy: qsTr("Conversation runs by itself. You finish each other's sentences, mostly correctly."), hard: qsTr("You hear the same words and take away different things. Check before you assume.") },
        "Sun-Mercury": { easy: qsTr("One of you puts words to what the other is trying to do."), hard: qsTr("Advice can sound like criticism. Ask whether it is wanted first.") },
        "Moon-Mercury": { easy: qsTr("Feelings can be talked about, which is rarer than it sounds."), hard: qsTr("One explains while the other just wanted to be heard.") },
        "Mercury-Venus": { easy: qsTr("Kind words, shared jokes and a similar ear for things."), hard: qsTr("Small jokes land wrong now and then. Nothing a plain sorry can't fix.") },
        "Mercury-Mars": { easy: qsTr("Quick, lively talk. You sharpen each other's ideas."), hard: qsTr("Debates turn into arguments quickly. Someone has to want to stop.") },
        "Sun-Saturn": { easy: qsTr("One gives the other structure. You take each other seriously, and that lasts."), hard: qsTr("One can feel judged and the other left with all the duties. It holds, but it weighs.") },
        "Moon-Saturn": { easy: qsTr("Steady, dependable care. You are there when it counts."), hard: qsTr("One may feel shut out when they need comfort most. Warmth has to be shown on purpose.") },
        "Venus-Saturn": { easy: qsTr("Loyal affection that grows slowly and stays."), hard: qsTr("Love with conditions, or a feeling of never doing enough. Be generous first.") },
        "Mercury-Saturn": { easy: qsTr("You make good plans together and stick to them."), hard: qsTr("One brings ideas and the other brings objections. Both are useful, but not at the same moment.") },
        "Sun-Jupiter": { easy: qsTr("You bring each other luck, or at least confidence. You think bigger together."), hard: qsTr("You encourage each other to overdo it. Fun, and sometimes expensive.") },
        "Moon-Jupiter": { easy: qsTr("Generous and forgiving. You cheer each other up."), hard: qsTr("Big promises and big feelings. Keep an eye on which ones are kept.") },
        "Venus-Jupiter": { easy: qsTr("Pleasure and good times. You spoil each other, and nobody minds."), hard: qsTr("Too much of a good thing. Someone should look at the bill.") },
        "Sun-Ascendant": { easy: qsTr("You noticed each other at once, and liked what you saw."), hard: qsTr("The first impression was mixed. You are more alike, or more different, than it seemed.") },
        "Moon-Ascendant": { easy: qsTr("You feel familiar to each other, as if you had met before."), hard: qsTr("One reads the other's face wrongly at times. Ask instead of guessing.") },
        "Venus-Ascendant": { easy: qsTr("You find each other good to look at and easy to be around."), hard: qsTr("The liking is there, but your styles differ. Let each other be.") },
        "Mars-Ascendant": { easy: qsTr("You wake each other up. There is a physical ease between you."), hard: qsTr("One comes on stronger than the other likes. A little less force goes a long way.") }
    })
    // By the elements of the two Suns, in the order fire, earth, air, water.
    readonly property var elements: ({
        "0-0": qsTr("Two fire signs: warm, quick and loud. Plenty of energy, and nobody watching the stove."),
        "0-1": qsTr("Fire and earth: one starts things and the other finishes them, if neither loses patience first."),
        "0-2": qsTr("Fire and air: air feeds the flame. Ideas turn into plans, and plans into trips."),
        "0-3": qsTr("Fire and water: steam. Strong feelings on both sides, shown in opposite ways."),
        "1-1": qsTr("Two earth signs: solid, practical and loyal. Remember to do something pointless now and then."),
        "1-2": qsTr("Earth and air: one wants it to work and the other wants it to be interesting. Together it can be both."),
        "1-3": qsTr("Earth and water: things grow here. One gives shape, and the other gives feeling."),
        "2-2": qsTr("Two air signs: the talk never ends. Somebody will have to decide in the end."),
        "2-3": qsTr("Air and water: one thinks about it and the other feels it. You need a translator, and can become one."),
        "3-3": qsTr("Two water signs: you understand each other without words, and sink together too. Keep a window open.")
    })
    readonly property var aspects: ({ conjunct: qsTr("meets"), sextile: qsTr("sextile"), square: qsTr("square"), trine: qsTr("trine"), opposite: qsTr("opposite") })
    readonly property var sides: ({
        spark: { name: qsTr("Spark"), about: qsTr("Attraction and energy") },
        feeling: { name: qsTr("Warmth"), about: qsTr("Feeling safe and cared for") },
        talk: { name: qsTr("Talk"), about: qsTr("How easily you understand each other") },
        staying: { name: qsTr("Staying power"), about: qsTr("Loyalty, patience and good will") }
    })
    readonly property var levels: ["", qsTr("Low"), qsTr("Fairly low"), qsTr("Average"), qsTr("High"), qsTr("Very high")]
}
