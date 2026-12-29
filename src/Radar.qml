import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// The rain round the town, small; the page Rain map has it large.
ColumnLayout {
    id: root
    spacing: 10

    Title {
        small: true
        text: qsTr("Rain radar")
    }
    Panel {
        Layout.fillWidth: true
        Layout.preferredHeight: 272
        density: 0
        RainMap {
            id: map
            anchors.fill: parent
            anchors.margins: 6
            still: true
            zoom: 6.5
        }
        TapHandler { onTapped: win.go("map") }
        HoverHandler { cursorShape: Qt.PointingHandCursor }
    }
    RainTime { Layout.fillWidth: true; map: map }
    RowLayout {
        Layout.fillWidth: true
        RainCredit { Layout.fillWidth: true }
        PixelButton { objectName: "openMap"; text: qsTr("Open the map"); onClicked: win.go("map") }
    }
}
