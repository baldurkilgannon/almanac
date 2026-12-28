import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// Birth dates of well-known people, from Wikidata.
ColumnLayout {
    id: root

    readonly property bool typing: field.activeFocus
    signal cancelled()

    spacing: 14
    Component.onCompleted: { charts.clearSearch(); field.forceActiveFocus() }

    component Text_: Label {
        Layout.fillWidth: true
        horizontalAlignment: Text.AlignLeft
        wrapMode: Text.Wrap
    }

    Title { Layout.fillWidth: true; text: qsTr("Find somebody famous") }
    Text_ { opacity: 0.75; text: qsTr("The name you type is sent to wikidata.org, the database behind Wikipedia. It knows birth dates but not times, so these charts have no houses or rising sign.") }
    RowLayout {
        spacing: 12
        TextField {
            id: field
            objectName: "famousName"
            Layout.preferredWidth: 360
            maximumLength: 80
            placeholderText: qsTr("Name")
            font.family: win.font.family
            onAccepted: charts.search(text)
            Keys.onEscapePressed: root.cancelled()
        }
        Button { text: qsTr("Search"); enabled: field.text.trim().length > 1 && !charts.busy; Material.roundedScale: theme.radius; onClicked: charts.search(field.text) }
    }
    Text_ {
        objectName: "famousTrouble"
        visible: text !== ""
        text: charts.busy ? qsTr("Looking…") : ({
            nobody: qsTr("Nobody by that name with a known birth date."), nodate: qsTr("Their exact birth date isn't known, or it is before 1600."),
            young: qsTr("Only adults can be added from here."),
            network: qsTr("Wikidata didn't answer. Are you online?"), disk: qsTr("It couldn't be saved. Is the disk full?")
        })[charts.trouble] || ""
    }
    Repeater {
        model: charts.found
        Rectangle {
            id: hit
            required property int index
            required property var modelData
            objectName: "famous." + index
            Layout.fillWidth: true
            Layout.maximumWidth: 620
            implicitHeight: texts.implicitHeight + 18
            radius: Math.min(4, theme.radius)
            color: over.hovered ? theme.colors.selection : "transparent"
            border.color: Qt.alpha(theme.foreground, 0.2)
            Column {
                id: texts
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.margins: 12
                anchors.verticalCenter: parent.verticalCenter
                spacing: 2
                Label { width: parent.width; horizontalAlignment: Text.AlignLeft; textFormat: Text.PlainText; text: hit.modelData.name; elide: Text.ElideRight }
                Label { width: parent.width; horizontalAlignment: Text.AlignLeft; textFormat: Text.PlainText; text: hit.modelData.about; opacity: 0.65; font.pixelSize: 12; elide: Text.ElideRight }
            }
            HoverHandler { id: over; cursorShape: Qt.PointingHandCursor }
            TapHandler { onTapped: charts.add(hit.modelData.id) }
        }
    }
    Button { text: qsTr("Cancel"); flat: true; Material.roundedScale: theme.radius; onClicked: root.cancelled() }
}
