import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// The rain over a map of the world, to move about in.
ColumnLayout {
    id: root
    spacing: 0

    function go(x, y) { map.pan(-x * map.width / 5, -y * map.height / 5) }
    function closer(by) { map.closer(by) }
    function play() { if (time.frames.length > 1) time.playing = !time.playing }
    property string homed
    function town() { return map.placed ? weather.place.latitude + "," + weather.place.longitude : "" }
    function home() {
        homed = town()
        map.latitude = Qt.binding(() => map.placed ? weather.place.latitude : 25)
        map.longitude = Qt.binding(() => map.placed ? weather.place.longitude : 0)
        map.zoom = map.placed ? 7 : Math.max(map.least, 2.5)
    }
    Component.onCompleted: home()
    Connections {
        target: weather
        // Which also tells of a change from miles to kilometers.
        function onPlaceChanged() { if (root.town() !== root.homed) root.home() }
    }

    RowLayout {
        Layout.fillWidth: true
        Layout.margins: 28
        Layout.topMargin: 24
        Layout.bottomMargin: 14
        spacing: 16
        Title { Layout.fillWidth: true; text: qsTr("Rain map") }
        Choice {
            objectName: "mapKind"
            options: [{ value: "terrain", label: qsTr("Terrain") }, { value: "metro", label: qsTr("Metro") }]
            value: look.mapKind
            onChosen: value => look.mapKind = value
        }
    }

    Item {
        Layout.fillWidth: true
        Layout.fillHeight: true
        RainMap { id: map; objectName: "rainMap"; anchors.fill: parent }

        Column {
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.margins: 14
            spacing: 6
            PixelButton { width: 40; leftPadding: 0; rightPadding: 0; objectName: "mapCloser"; text: "+"; Accessible.name: qsTr("Closer"); enabled: map.zoom < map.most; onClicked: map.closer(0.5) }
            PixelButton { width: 40; leftPadding: 0; rightPadding: 0; text: "−"; Accessible.name: qsTr("Further away"); enabled: map.zoom > map.least; onClicked: map.closer(-0.5) }
        }
        PixelButton {
            objectName: "mapHome"
            anchors.left: parent.left
            anchors.top: parent.top
            anchors.margins: 14
            visible: map.placed
            text: weather.place.name || ""
            Accessible.name: qsTr("Back to your town")
            onClicked: root.home()
        }

        // How far a stretch of the map is.
        Panel {
            anchors.left: parent.left
            anchors.bottom: parent.bottom
            anchors.margins: 14
            width: Math.max(scaleText.implicitWidth, bar.width) + 20
            height: 38
            color: Qt.alpha(theme.background, 0.82)
            density: 0
            readonly property real unit: weather.imperial ? 1.609344 : 1
            readonly property real round: {
                const most = map.km * 130 / unit, ten = Math.pow(10, Math.floor(Math.log10(most)))
                return ten * (most >= 5 * ten ? 5 : most >= 2 * ten ? 2 : 1)
            }
            Label { id: scaleText; x: 10; y: 5; font.pixelSize: 12; text: weather.imperial ? qsTr("%1 miles").arg(parent.round) : qsTr("%1 km").arg(parent.round) }
            Rectangle { id: bar; x: 10; y: 27; height: 3; width: parent.round * parent.unit / map.km; color: theme.foreground }
        }

        Panel {
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            anchors.margins: 14
            visible: weather.radar.enabled
            width: legend.implicitWidth + 20
            height: legend.implicitHeight + 14
            color: Qt.alpha(theme.background, 0.82)
            density: 0
            // From light to heavy, the colors of RainViewer's Universal Blue.
            GridLayout {
                id: legend
                anchors.centerIn: parent
                columns: 2
                columnSpacing: 10
                rowSpacing: 3
                component Scale: Row {
                    property var tones
                    Repeater {
                        model: parent.tones
                        Rectangle { required property string modelData; width: 13; height: 10; color: modelData }
                    }
                }
                Label { font.pixelSize: 12; text: qsTr("Rain") }
                Scale { tones: ["#a99d78", "#d2c48b", "#6cd1eb", "#009ad5", "#0070a3", "#005180", "#ffe000", "#ff9f00", "#f23600", "#a80000", "#ff9fff"] }
                Label { font.pixelSize: 12; text: qsTr("Snow") }
                Scale { tones: ["#c8ffff", "#c0ffff", "#abebff", "#8bcbff", "#6babff", "#5595ff", "#4585ff", "#3575ff", "#2565ff", "#1555ff", "#0645ff"] }
                Label { Layout.columnSpan: 2; font.pixelSize: 12; opacity: 0.8; text: qsTr("Slanted lines: no radar here") }
            }
        }

        // Nothing is asked for before this.
        Panel {
            objectName: "radarOff"
            visible: !weather.radar.enabled
            anchors.centerIn: parent
            width: Math.min(440, parent.width - 160)
            height: offer.implicitHeight + 40
            color: theme.background
            edge: theme.accent
            density: 0
            ColumnLayout {
                id: offer
                anchors.centerIn: parent
                width: parent.width - 40
                spacing: 12
                Title { small: true; Layout.fillWidth: true; text: qsTr("See the rain") }
                Label {
                    Layout.fillWidth: true
                    horizontalAlignment: Text.AlignLeft
                    wrapMode: Text.Wrap
                    text: qsTr("The map comes with Almanac. The rain comes from RainViewer, which is told which part of the map you look at and, like any website, sees your internet address.")
                }
                PixelButton { objectName: "turnOnRadar"; highlighted: true; text: qsTr("Turn on the rain radar"); onClicked: weather.radar.enabled = true }
            }
        }
    }

    ColumnLayout {
        Layout.fillWidth: true
        Layout.margins: 28
        Layout.topMargin: 12
        Layout.bottomMargin: 14
        spacing: 6
        RainTime { id: time; visible: weather.radar.enabled; Layout.fillWidth: true; map: map }
        RainCredit { Layout.fillWidth: true }
        Label {
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignLeft
            wrapMode: Text.Wrap
            opacity: 0.65
            font.pixelSize: 12
            text: qsTr("Almanac doesn't send storm warnings. In dangerous weather, follow your official weather service.")
        }
    }
}
