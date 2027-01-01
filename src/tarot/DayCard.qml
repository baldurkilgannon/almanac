import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "Daily.js" as Daily

// The card of the day: face down until it is turned over, then what it says.
RowLayout {
    id: root

    required property real now
    // A smaller card with only its keywords.
    property bool brief: false
    // On a television: face up whatever was turned over here, and nothing to press.
    property bool tv: false
    property real size: tv ? 116 : brief ? 132 : 280
    readonly property int day: Daily.dayNumber(new Date(now))
    readonly property var drawn: Daily.draw(day)
    readonly property bool reversed: drawn.reversed && backend.plugins.tarot.settings.reversals !== false
    readonly property var deck: backend.decks.find(d => d.slug === backend.deck) || backend.decks[0] || null
    // In the words of the deck in use, whichever deck is being looked through.
    readonly property var words: Object.assign({}, backend.cardTexts, deck ? deck.readings : {})
    readonly property string name: words[drawn.id + ".name"] || drawn.id
    function reading(key) { return words[drawn.id + "." + side + "." + key] || "" }
    readonly property bool turned: tv || look.turnedDay === day
    readonly property string side: reversed ? "down" : "up"

    visible: !!deck
    spacing: brief ? 16 : 24

    component Text_: Label {
        Layout.fillWidth: true
        horizontalAlignment: Text.AlignLeft
        wrapMode: Text.Wrap
        textFormat: Text.PlainText
        lineHeight: root.tv ? 1.1 : 1.25
    }

    Rectangle {
        id: card
        objectName: root.brief ? "dayCardSmall" : "dayCard"
        Layout.alignment: Qt.AlignTop
        implicitHeight: root.size
        implicitWidth: Math.round(implicitHeight * (root.deck ? root.deck.aspect : 0.625))
        color: root.deck ? root.deck.card : "transparent"
        border.color: over.hovered || activeFocus ? theme.accent : root.deck ? root.deck.line : "transparent"
        activeFocusOnTab: true
        Accessible.role: Accessible.Button
        Accessible.name: root.turned ? root.name : qsTr("Turn the card over")
        function press() {
            if (root.turned) win.showCard(root.drawn.index, root.deck.slug)
            else look.turnedDay = root.day
        }
        Keys.onReturnPressed: press()
        Keys.onSpacePressed: press()
        Image {
            anchors.fill: parent
            anchors.margins: 2
            source: !root.deck ? "" : root.turned ? root.deck.cards[root.drawn.index] : root.deck.back
            rotation: root.turned && root.reversed ? 180 : 0
            sourceSize.height: 600
            fillMode: Image.PreserveAspectCrop
            asynchronous: true
            mipmap: true
        }
        HoverHandler { id: over; cursorShape: Qt.PointingHandCursor }
        TapHandler { onTapped: card.press() }
    }
    ColumnLayout {
        Layout.fillWidth: true
        Layout.alignment: root.brief ? Qt.AlignVCenter : Qt.AlignTop
        spacing: root.brief ? 6 : 10
        Label { font.pixelSize: root.tv ? 14 : 12; opacity: 0.65; text: qsTr("Card of the day") }
        Title {
            objectName: root.brief ? "dayCardNameSmall" : "dayCardName"
            Layout.fillWidth: true
            small: true
            textFormat: Text.PlainText
            text: root.turned ? root.name + (root.reversed ? " · " + qsTr("Reversed") : "") : qsTr("Your card is waiting")
        }
        Text_ { color: theme.accent; visible: text !== ""; text: root.turned ? root.reading("key") : "" }
        Text_ { visible: !root.turned; opacity: 0.75; text: qsTr("Click the card to turn it over.") }
        Text_ { visible: root.turned && !root.brief; text: root.reading("text") }
        Text_ { visible: root.turned && !root.brief; opacity: 0.75; font.italic: true; objectName: "dayCardAsk"; text: root.reading("ask") }
        PixelButton { visible: root.turned && !root.brief; text: qsTr("More about the card"); onClicked: win.showCard(root.drawn.index, root.deck.slug) }
    }
}
