import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// The decks on the left, the one picked laid out on the right.
Item {
    id: root

    property string looking: backend.deck
    property int large: -1

    readonly property var about: backend.plugins.tarot
    readonly property bool canChoose: about.onBar && about.supports.indexOf("deck") !== -1
    readonly property int index: Math.max(0, backend.decks.findIndex(d => d.slug === looking))
    readonly property var deck: backend.decks[index] || null

    function step(by) {
        if (large >= 0) large = (large + by + 78) % 78
    }
    function pick(by) {
        if (large < 0 && backend.decks.length > 0)
            looking = backend.decks[Math.max(0, Math.min(backend.decks.length - 1, index + by))].slug
    }
    function use() {
        if (canChoose && deck && deck.missing === 0) backend.set("tarot", "deck", deck.slug)
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 28
        spacing: 20

        Title { text: qsTr("Tarot") }
        Notice { plugin: "tarot"; pluginName: qsTr("Tarot"); needs: ["deck", "reversals"] }

        Setting {
            name: qsTr("Reversed cards")
            about: qsTr("Some cards come up upside down, with another meaning")
            enabled: root.about.onBar
            Switch {
                objectName: "reversals"
                checked: root.about.settings.reversals !== false
                onToggled: {
                    backend.set("tarot", "reversals", checked)
                    checked = Qt.binding(() => root.about.settings.reversals !== false)
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 24

            ColumnLayout {
                Layout.preferredWidth: 220
                Layout.maximumWidth: 220
                Layout.fillHeight: true
                spacing: 8

                ListView {
                    id: list
                    objectName: "decks"
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    spacing: 2
                    model: backend.decks
                    delegate: Rectangle {
                        id: entry
                        required property var modelData
                        width: ListView.view.width
                        height: texts.implicitHeight + 20
                        radius: Math.min(4, theme.radius)
                        color: root.deck && modelData.slug === root.deck.slug ? theme.colors.selection : "transparent"

                        Column {
                            id: texts
                            anchors.left: parent.left
                            anchors.right: parent.right
                            anchors.margins: 12
                            anchors.verticalCenter: parent.verticalCenter
                            spacing: 2
                            Label {
                                width: parent.width
                                textFormat: Text.PlainText
                                text: entry.modelData.name
                                elide: Text.ElideRight
                            }
                            Label {
                                width: parent.width
                                visible: text !== ""
                                text: entry.modelData.missing > 0 ? qsTr("%Ln cards missing", "", entry.modelData.missing)
                                    : root.canChoose && entry.modelData.slug === backend.deck ? qsTr("In use") : ""
                                color: entry.modelData.missing > 0 ? (theme.colors.red || theme.foreground) : theme.accent
                                font.pixelSize: 12
                            }
                        }
                        MouseArea {
                            anchors.fill: parent
                            onClicked: root.looking = entry.modelData.slug
                            onDoubleClicked: root.use()
                        }
                    }
                }
                Button {
                    Layout.fillWidth: true
                    text: qsTr("Open decks folder")
                    Material.roundedScale: theme.radius
                    onClicked: backend.openDecksFolder()
                }
            }

            Label {
                visible: !root.deck
                Layout.fillWidth: true
                Layout.fillHeight: true
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
                wrapMode: Text.Wrap
                text: qsTr("No decks yet. Put a deck's folder in the decks folder and it shows up here.")
                opacity: 0.65
            }

            ColumnLayout {
                visible: !!root.deck
                Layout.fillWidth: true
                Layout.fillHeight: true
                spacing: 12

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 16
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 2
                        Title {
                            objectName: "deckName"
                            Layout.fillWidth: true
                            textFormat: Text.PlainText
                            text: root.deck ? root.deck.name : ""
                            font.pixelSize: 16
                            wrapMode: Text.NoWrap
                            elide: Text.ElideRight
                        }
                        Label {
                            Layout.fillWidth: true
                            textFormat: Text.PlainText
                            text: root.deck ? [root.deck.artist, root.deck.license].filter(s => s !== "").join(" · ") : ""
                            opacity: 0.65
                            elide: Text.ElideRight
                        }
                    }
                    Button {
                        id: useButton
                        objectName: "useDeck"
                        text: root.deck && root.canChoose && root.deck.slug === backend.deck ? qsTr("In use") : qsTr("Use this deck")
                        enabled: root.canChoose && !!root.deck && root.deck.missing === 0 && root.deck.slug !== backend.deck
                        highlighted: enabled
                        Material.roundedScale: theme.radius
                        onClicked: root.use()
                        contentItem: Label {
                            text: useButton.text
                            font: useButton.font
                            color: useButton.enabled ? theme.accentForeground : theme.foreground
                            opacity: useButton.enabled ? 1 : 0.5
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                        }
                    }
                }

                GridView {
                    id: grid
                    objectName: "cards"
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    boundsBehavior: Flickable.StopAtBounds
                    readonly property int columns: Math.max(3, Math.floor(width / 118))
                    cellWidth: Math.floor(width / columns)
                    cellHeight: Math.round((cellWidth - 10) / (root.deck ? root.deck.aspect : 0.625)) + 10
                    model: root.deck ? root.deck.cards : []
                    ScrollBar.vertical: ScrollBar {}
                    delegate: Item {
                        id: cell
                        required property int index
                        required property string modelData
                        width: grid.cellWidth
                        height: grid.cellHeight
                        Rectangle {
                            anchors.fill: parent
                            anchors.margins: 5
                            color: root.deck ? root.deck.card : "transparent"
                            border.color: hover.hovered ? theme.accent : root.deck ? root.deck.line : "transparent"
                            Image {
                                anchors.fill: parent
                                anchors.margins: 2
                                source: cell.modelData
                                sourceSize.height: 360
                                fillMode: Image.PreserveAspectCrop
                                asynchronous: true
                                mipmap: true
                            }
                            HoverHandler { id: hover; cursorShape: Qt.PointingHandCursor }
                            TapHandler { onTapped: if (cell.modelData !== "") root.large = cell.index }
                        }
                    }
                }
            }
        }
    }

    // One card as large as the window allows, over everything on the page.
    Rectangle {
        objectName: "largeCard"
        anchors.fill: parent
        visible: root.large >= 0
        color: Qt.alpha(theme.background, 0.94)
        MouseArea { anchors.fill: parent; onClicked: root.large = -1; onWheel: wheel => wheel.accepted = true }
        Image {
            anchors.fill: parent
            anchors.margins: 24
            source: root.large >= 0 && root.deck ? root.deck.cards[root.large] : ""
            sourceSize.height: 1600
            fillMode: Image.PreserveAspectFit
            asynchronous: true
            mipmap: true
        }
    }
}
