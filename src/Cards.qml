import QtQuick
import "Tarot.js" as Tarot

// What the tarot page says about a card beside its reading: the story of each
// of the major arcana, and how a suit and a number make up each of the others.
// The scenes described are those of the Rider-Waite-Smith deck.
QtObject {
    id: root

    required property var dictionary
    // The names and readings, by card id, from the tarot plugin and the deck.
    property var texts: ({})

    readonly property var majors: [
        qsTr("A young traveler steps toward a cliff edge with a small bag, a white rose and a dog at the heels. The card has no number, or zero: it belongs before the beginning and after the end."),
        qsTr("One hand points up and the other down, bringing what is above to earth. A cup, a sword, a wand and a coin lie on the table: all four suits, ready for use. Older decks show a street conjurer."),
        qsTr("She sits between a black pillar and a white one, with a scroll half hidden in her robe and the Moon at her feet. Older decks call her the Popess."),
        qsTr("A woman at ease in a ripe wheat field, with a crown of twelve stars. She stands for nature, plenty and motherhood in the widest sense."),
        qsTr("An old king on a stone throne carved with rams' heads, armor under his robe and bare mountains behind. Order, rules, and the weight of keeping them."),
        qsTr("A religious teacher raises a hand to bless two followers, with crossed keys at his feet. Older decks call him the Pope. Tradition, and what is handed down."),
        qsTr("A man and a woman under an angel, with the tree of knowledge and its snake behind her. Older decks show a man choosing between two women, and choice is still at the heart of the card."),
        qsTr("A warrior in a chariot drawn by two sphinxes, one black and one white, with no reins. It moves because the driver holds two opposites to one course by will."),
        qsTr("A woman calmly closes a lion's mouth with her hands. Strength here is patience, not force. In older decks this card is number 11 and Justice is 8; Waite swapped them to fit the zodiac."),
        qsTr("An old man on a snowy peak holds up a lantern with a star inside. He has gone off alone to see better, and the light also shows others the way. In early decks he held an hourglass and stood for time."),
        qsTr("A wheel covered in letters and signs turns in the sky while creatures rise and fall with it. The four winged figures reading in the corners stay still. Nobody stays on top, or at the bottom."),
        qsTr("A crowned figure with scales in one hand and an upright sword in the other. Unlike most statues of Justice, she wears no blindfold. Cause and effect, and an honest account."),
        qsTr("A man hangs by one foot from a living tree, with a calm face and a halo. In old Italy traitors were shown this way. Waite made it a willing pause that lets you see things the other way up."),
        qsTr("A skeleton in armor rides past a fallen king while a child looks on and the Sun stands between two towers. It is almost never read as an actual death, but as an ending that clears the way."),
        qsTr("An angel with one foot on land and one in water pours between two cups. To temper is to mix in the right measure, as wine was once mixed with water."),
        qsTr("A man and a woman stand chained to the Devil's block, but the chains are loose enough to lift off. A dark echo of the Lovers. Habits, cravings, and what keeps us there."),
        qsTr("Lightning knocks the crown off a tower and two people fall. Something built on a bad footing comes down fast. It hurts, and it lets the air in."),
        qsTr("A naked woman pours water on land and pool under one large star and seven small ones. It comes right after the Tower: quiet, and hope after a hard time."),
        qsTr("A path runs between two towers while a dog and a wolf howl and a crayfish crawls out of the water. Nothing is quite what it looks like by this light."),
        qsTr("A child rides a white horse past a wall of sunflowers under a big, plain Sun. After the Moon's doubts, things are simply visible."),
        qsTr("An angel blows a trumpet and people rise from their coffins with open arms. The end of the world as a wake-up call. Taking stock, and answering."),
        qsTr("A dancer inside a wreath, with the four figures from the Wheel of Fortune in the corners. The last card: something is finished and whole, and the Fool can set out again.")
    ]
    readonly property var suits: ({
        wands: qsTr("Wands are the suit of fire: work, ideas, ambition and energy."),
        cups: qsTr("Cups are the suit of water: love, feelings, friendship and dreams."),
        swords: qsTr("Swords are the suit of air: thought, truth, words and conflict."),
        pentacles: qsTr("Pentacles are the suit of earth: money, home, health and craft.")
    })
    readonly property var ranks: [
        qsTr("An ace is the suit in its purest form: a gift, a seed, a beginning."),
        qsTr("Twos are about pairs: a choice, a balance, a meeting."),
        qsTr("Threes are the first results, and what happens when others join in."),
        qsTr("Fours are stable, like the legs of a table. They can be restful or stuck."),
        qsTr("Fives break up the calm of the fours. Trouble, loss or a contest, halfway through."),
        qsTr("Sixes find a balance again: help, relief and moving on."),
        qsTr("Sevens are a test: time to look hard, hold out or think again."),
        qsTr("Eights are about movement and effort, or being held back from both."),
        qsTr("Nines are nearly the end, with the suit at close to full strength."),
        qsTr("Tens are the suit completed, sometimes to the point of too much."),
        qsTr("Pages are beginners and messengers: curious, keen and still learning."),
        qsTr("Knights go out and act on their suit, often too far."),
        qsTr("Queens know their suit from the inside, and use it to look after things."),
        qsTr("Kings have mastered their suit and use it to lead.")
    ]
    readonly property var elements: ({ fire: qsTr("Fire"), water: qsTr("Water"), air: qsTr("Air"), earth: qsTr("Earth") })

    function name(id) { return texts[id + ".name"] || id }
    function reading(id, key) { return texts[id + "." + key] || "" }
    function about(id) {
        const card = Tarot.parts(id)
        return card.suit === "major" ? majors[card.number] : suits[card.suit] + " " + ranks[card.number - 1]
    }
    // The dictionary's words for a card, to look up: { key, name }.
    function links(id) {
        const card = Tarot.parts(id), found = []
        const add = key => found.push({ key: key, name: dictionary.entry(key).name })
        add(card.suit === "major" ? "majorArcana" : card.suit)
        if (card.suit !== "major" && card.number > 10) add("court")
        const match = Tarot.matches(id)
        if (match.element) found.push({ key: "element", name: elements[match.element] })
        if (match.planet) add("planet." + match.planet)
        if (match.sign) add("sign." + match.sign)
        return found
    }
    // The cards as dictionary entries.
    function entries() {
        return Tarot.ids().filter(id => texts[id + ".name"]).map(id => ({
            group: "card", key: id, card: Tarot.ids().indexOf(id), name: name(id), wiki: Tarot.article(id),
            text: [reading(id, "up.key"), about(id)].filter(s => s !== "").join(".\n\n")
        }))
    }
}
