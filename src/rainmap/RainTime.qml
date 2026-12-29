import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// The time of the rain on a map, a slider through the hour before, and Play.
RowLayout {
    id: root

    required property RainMap map
    readonly property var frames: weather.radar.frames
    property alias playing: play.checked
    readonly property var frame: map.frame
    readonly property bool ready: !!frame && frame.tiles.length > 0

    // Back at the newest one whenever there are others.
    readonly property real newest: frames.length ? frames[frames.length - 1].time : 0
    onNewestChanged: last()
    function last() { map.index = Qt.binding(() => weather.radar.frames.length - 1) }
    onVisibleChanged: if (!visible) { play.checked = false; last() }
    // The hour before is asked for while it plays, again after the map was out of view.
    readonly property bool rolling: playing && map.viewing
    onRollingChanged: if (rolling) weather.radar.wantPast(true)
    spacing: 12

    // The town's clock, or this computer's without a town.
    function clock(ms) { return weather.clock(ms + (weather.now.offset !== undefined ? weather.now.offset * 1000 : -new Date(ms).getTimezoneOffset() * 60000)) }

    Label {
        objectName: "rainTime"
        Layout.minimumWidth: 72
        text: root.ready ? root.clock(root.frame.time) : weather.radar.failed ? qsTr("Radar unavailable") : qsTr("Loading radar…")
    }
    PixelSlider {
        Layout.fillWidth: true
        Layout.preferredWidth: 1
        Accessible.name: qsTr("The past hour of rain")
        from: 0
        to: Math.max(1, root.frames.length - 1)
        enabled: root.frames.length > 1
        value: root.map.index
        // The slider holds the value to its old end if that is set later.
        onToChanged: value = Qt.binding(() => root.map.index)
        stepSize: 1
        onMoved: {
            play.checked = false
            weather.radar.wantPast(true)
            root.map.index = Math.round(value)
        }
    }
    PixelButton {
        id: play
        objectName: "playRain"
        enabled: root.frames.length > 1
        checkable: true
        text: checked ? qsTr("Pause") : qsTr("Play")
    }
    Timer {
        running: root.map.viewing && play.checked && play.enabled
        interval: root.map.index === root.frames.length - 1 ? 1500 : 500
        repeat: true
        onTriggered: {
            // Only those that are here already.
            for (let i = 1; i <= root.frames.length; ++i) {
                const at = (root.map.index + i) % root.frames.length
                if (root.frames[at].whole) { root.map.index = at; return }
            }
        }
    }
}
