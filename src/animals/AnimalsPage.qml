import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts
import "Pixels.js" as Pixels

// The birds and animals about at this time of year, and the lore of a few.
Flickable {
    id: root

    required property real now
    readonly property bool placed: !!weather.place.name
    readonly property string month: translator.language ? new Date(now).toLocaleString(Qt.locale(), "MMMM") : ""
    property var asked: null

    function explain(animal) {
        asked = animal
        const entry = { group: "animal", kind: animal.group, key: "", icon: Pixels.animal(animal.name, animal.group), name: animal.name, text: qsTr("Looking…"), wiki: animal.latin }
        info.tell(entry, animal.latin + (animal.special ? "  ·  " + qsTr("best seen now") : ""))
        wildlife.describe(animal.id)
    }

    contentHeight: column.implicitHeight + 56
    boundsBehavior: Flickable.StopAtBounds
    ScrollBar.vertical: ScrollBar {}
    readonly property bool viewing: visible && win.foreground
    onViewingChanged: wildlife.setViewing(viewing)
    Component.onCompleted: wildlife.setViewing(viewing)

    Connections {
        target: wildlife
        function onTold(id, text, article, photo) {
            if (!root.asked || root.asked.id !== id || !info.visible || !info.entry || info.entry.name !== root.asked.name) return
            info.entry = Object.assign({}, info.entry, { photo: photo, text: text || qsTr("Nothing more is known here. Try Wikipedia."), wiki: article || root.asked.latin })
        }
    }

    // When the user last saw one, by the journal.
    function met(name) {
        const last = journal.entries.find(e => e.kind === "animal" && e.name.toLowerCase() === name.toLowerCase())
        return last && translator.language ? qsTr("You saw one %1").arg(new Date(last.date + "T12:00:00").toLocaleString(Qt.locale(), "d MMM")) : ""
    }

    component Text_: Label {
        Layout.fillWidth: true
        horizontalAlignment: Text.AlignLeft
        wrapMode: Text.Wrap
    }
    component Tile: Panel {
        id: tile
        property string picture
        property string name
        property string note
        signal picked()
        width: 246
        height: 52
        color: over.hovered ? theme.colors.selection : "transparent"
        PixelIcon { id: icon; anchors.left: parent.left; anchors.leftMargin: 8; anchors.verticalCenter: parent.verticalCenter; picture: tile.picture }
        Column {
            anchors.left: icon.right
            anchors.right: parent.right
            anchors.leftMargin: 12
            anchors.rightMargin: 6
            anchors.verticalCenter: parent.verticalCenter
            spacing: 2
            Label { width: parent.width; horizontalAlignment: Text.AlignLeft; textFormat: Text.PlainText; text: tile.name; wrapMode: Text.Wrap; maximumLineCount: tile.note ? 1 : 2; elide: Text.ElideRight }
            Label { visible: text !== ""; width: parent.width; horizontalAlignment: Text.AlignLeft; text: tile.note; color: theme.accent; font.pixelSize: 12; elide: Text.ElideRight }
        }
        HoverHandler { id: over; cursorShape: Qt.PointingHandCursor }
        TapHandler { onTapped: tile.picked() }
    }
    component Seen: ColumnLayout {
        id: seen
        property string title
        property var list: []
        property string tag
        visible: list.length > 0
        Layout.fillWidth: true
        spacing: 8
        Title { text: seen.title; small: true }
        Flow {
            Layout.fillWidth: true
            spacing: 6
            Repeater {
                model: seen.list
                Tile {
                    required property int index
                    required property var modelData
                    objectName: seen.tag + "." + index
                    picture: Pixels.animal(modelData.name, modelData.group)
                    name: modelData.name
                    note: root.met(modelData.name) || (modelData.special ? qsTr("Best seen now") : "")
                    onPicked: root.explain(modelData)
                }
            }
        }
    }

    ColumnLayout {
        id: column
        x: 28
        y: 28
        width: root.width - 56
        spacing: 20

        RowLayout {
            Layout.fillWidth: true
            spacing: 16
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 6
                Title { Layout.fillWidth: true; text: qsTr("Birds and animals") }
                Text_ {
                    visible: wildlife.on && root.placed
                    textFormat: Text.PlainText
                    opacity: 0.75
                    text: root.placed ? qsTr("Most seen around %1 in %2").arg(weather.place.name).arg(root.month) : ""
                }
            }
            PixelButton { objectName: "sawAnimal"; text: qsTr("I saw an animal"); onClicked: win.saw({ kind: "animal" }) }
        }

        ColumnLayout {
            visible: !wildlife.on || !root.placed
            Layout.fillWidth: true
            spacing: 12
            Text_ {
                text: root.placed ? qsTr("See which birds and animals people meet around your town at this time of year. For that, its position, rounded to about ten kilometres, is sent once a month to inaturalist.org, where people all over the world share what they see.")
                    : qsTr("Pick a town to see which birds and animals are about near you at this time of year.")
            }
            PixelButton {
                objectName: "lookAround"
                text: root.placed ? qsTr("Look around %1").arg(weather.place.name) : qsTr("Pick a town")
                onClicked: { if (root.placed) wildlife.on = true; else win.go("weather") }
            }
        }
        Text_ { visible: wildlife.busy && wildlife.birds.length === 0 && root.placed; opacity: 0.7; text: qsTr("Looking around…") }
        RowLayout {
            visible: wildlife.problem !== "" && !wildlife.busy
            Layout.fillWidth: true
            Text_ { textFormat: Text.PlainText; color: theme.colors.red || theme.foreground; text: qsTr("Couldn't load the sightings. Wait a while and try again.") }
            PixelButton { text: qsTr("Try again"); onClicked: wildlife.refresh() }
        }

        Seen { title: qsTr("Birds"); tag: "bird"; list: wildlife.birds }
        Seen { title: qsTr("Other animals"); tag: "other"; list: wildlife.others }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 8
            Title { text: qsTr("Signs and sayings"); small: true }
            Text_ { opacity: 0.75; text: qsTr("What some familiar animals were said to foretell, and when to look for them.") }
            Flow {
                Layout.fillWidth: true
                spacing: 6
                Repeater {
                    model: glossary.entries.filter(e => e.group === "animal")
                    Tile {
                        required property var modelData
                        objectName: "lore." + modelData.key
                        picture: modelData.icon
                        name: modelData.name
                        note: root.met(modelData.name)
                        onPicked: info.show(modelData.key)
                    }
                }
            }
        }

        RowLayout {
            visible: wildlife.on
            Layout.fillWidth: true
            Text_ {
                opacity: 0.6
                font.pixelSize: 12
                textFormat: Text.StyledText
                linkColor: theme.accent
                text: qsTr("Sightings from %1, so the list leans towards what is easy to photograph.").arg('<a href="https://www.inaturalist.org/">iNaturalist</a>')
                onLinkActivated: link => Qt.openUrlExternally(link)
            }
            PixelButton { objectName: "stopLooking"; flat: true; text: qsTr("Turn off"); onClicked: wildlife.on = false }
        }
    }
}
