import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts
import "Tarot.js" as Tarot

// One card, as large as fits, with what it means beside it.
Rectangle {
    id: root

    property int index: -1
    property var deck: null
    readonly property string card: index >= 0 ? ids[index] : ""
    readonly property var ids: Tarot.ids()
    signal step(int by)
    signal closed()

    color: theme.background
    // Nothing under it hears the mouse.
    MouseArea { anchors.fill: parent; onWheel: wheel => wheel.accepted = true }
    onIndexChanged: words.contentY = 0

    component Text_: Label {
        Layout.fillWidth: true
        horizontalAlignment: Text.AlignLeft
        wrapMode: Text.Wrap
        textFormat: Text.PlainText
        lineHeight: 1.25
    }
    component Way: ColumnLayout {
        id: way
        property string title
        property string key
        visible: cards.reading(root.card, key + ".text") !== ""
        Layout.fillWidth: true
        spacing: 6
        Title { text: way.title; small: true }
        Text_ { objectName: "keywords." + way.key; color: theme.accent; text: cards.reading(root.card, way.key + ".key") }
        Text_ { text: cards.reading(root.card, way.key + ".text") }
        Text_ { opacity: 0.75; text: cards.reading(root.card, way.key + ".ask") }
    }

    RowLayout {
        anchors.fill: parent
        anchors.margins: 28
        spacing: 32

        Image {
            readonly property real aspect: root.deck ? root.deck.aspect : 0.625
            Layout.fillHeight: true
            Layout.preferredWidth: Math.min(height * aspect, root.width * (root.width > 760 ? 0.46 : 0.37))
            Layout.maximumWidth: root.width * (root.width > 760 ? 0.46 : 0.37)
            source: root.index >= 0 && root.deck ? root.deck.cards[root.index] : ""
            sourceSize.height: 1600
            fillMode: Image.PreserveAspectFit
            verticalAlignment: Image.AlignTop
            asynchronous: true
            mipmap: true
        }
        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 16

            RowLayout {
                Layout.fillWidth: true
                spacing: 8
                Label { visible: root.width > 760; Layout.fillWidth: true; horizontalAlignment: Text.AlignLeft; opacity: 0.65; text: qsTr("%1 of %2").arg((root.index + 1).toLocaleString(Qt.locale(), "f", 0)).arg((78).toLocaleString(Qt.locale(), "f", 0)) }
                Button { flat: true; text: qsTr("Previous"); Material.roundedScale: theme.radius; onClicked: root.step(-1) }
                Button { objectName: "nextCard"; flat: true; text: qsTr("Next"); Material.roundedScale: theme.radius; onClicked: root.step(1) }
                Item { Layout.fillWidth: !(root.width > 760) }
                Button { objectName: "closeCard"; text: qsTr("Close"); Material.roundedScale: theme.radius; onClicked: root.closed() }
            }
            Flickable {
                id: words
                Layout.fillWidth: true
                Layout.fillHeight: true
                contentHeight: column.implicitHeight
                clip: true
                boundsBehavior: Flickable.StopAtBounds
                ScrollBar.vertical: ScrollBar {}
                ColumnLayout {
                    id: column
                    width: parent.width - 14
                    spacing: 20
                    Title { objectName: "cardName"; Layout.fillWidth: true; textFormat: Text.PlainText; text: root.card ? cards.name(root.card) : "" }
                    // Its suit, planet, sign or element, each to look up.
                    Flow {
                        Layout.fillWidth: true
                        spacing: 8
                        Repeater {
                            model: root.card ? cards.links(root.card) : []
                            Rectangle {
                                id: chip
                                required property var modelData
                                objectName: "chip." + modelData.key
                                width: word.implicitWidth + 20
                                height: 30
                                radius: Math.min(4, theme.radius)
                                color: over.hovered ? theme.colors.selection : "transparent"
                                border.color: Qt.alpha(theme.foreground, 0.35)
                                Label { id: word; anchors.centerIn: parent; text: chip.modelData.name; font.pixelSize: 13 }
                                HoverHandler { id: over; cursorShape: Qt.PointingHandCursor }
                                TapHandler { onTapped: info.show(chip.modelData.key) }
                            }
                        }
                    }
                    Way { title: qsTr("Upright"); key: "up" }
                    Way { title: qsTr("Reversed"); key: "down" }
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 6
                        Title { text: qsTr("About the card"); small: true }
                        Text_ { objectName: "aboutCard"; text: root.card ? cards.about(root.card) : "" }
                        Text_ {
                            opacity: 0.6
                            font.pixelSize: 12
                            text: qsTr("Scenes are described as in the Rider-Waite-Smith deck; other decks draw them their own way.")
                        }
                    }
                    Button {
                        objectName: "cardWikipedia"
                        text: qsTr("Read more on Wikipedia")
                        Material.roundedScale: theme.radius
                        onClicked: Qt.openUrlExternally(glossary.link(Tarot.article(root.card)))
                    }
                }
            }
        }
    }
}
