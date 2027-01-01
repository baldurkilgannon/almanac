import QtQuick
import QtQuick.Controls
import "Garden.js" as Garden

// Some hours side by side: the time, the sky, the temperature as a line of
// pixels, and the chance of rain.
Item {
    id: root

    property var hours: []
    // The first one is the hour we are in.
    property bool fromNow: false
    // Larger, to be read across a room.
    property bool tv: false
    // There the line comes up closer under the pictures.
    readonly property int lift: tv ? 12 : 0
    readonly property real column: hours.length ? width / hours.length : 0
    readonly property var warmth: hours.map(h => h.temperature)
    readonly property real warmest: Math.max(...warmth)
    readonly property real coldest: Math.min(...warmth)

    function clock(ms) { return translator.language ? weather.clock(ms).replace(/[:.]00/, "") : "" }
    // How far down the line lies at an hour. A steady day stays nearly level.
    function depth(warm) { return 98 - lift + 30 * (0.5 + (((warmest + coldest) / 2 - warm) / Math.max(4, warmest - coldest))) }

    implicitHeight: 158 - lift

    Canvas {
        id: line
        anchors.fill: parent
        readonly property var ready: visible && win.foreground && [root.hours, width, theme.accent, look.style]
        onReadyChanged: if (ready) requestPaint()
        onPaint: {
            const ctx = getContext("2d"), n = root.hours.length
            ctx.reset()
            if (n < 2 || !root.column) return
            const first = root.column / 2, last = width - first, foot = 134 - root.lift
            if (look.style !== "pixel") {
                ctx.strokeStyle = theme.accent
                ctx.lineWidth = 2
                ctx.lineJoin = "round"
                root.warmth.forEach((warm, i) => ctx.lineTo(first + i * root.column, root.depth(warm)))
                ctx.stroke()
                return
            }
            for (let x = Math.floor(first / 3) * 3; x < last; x += 3) {
                const at = Math.max(0, Math.min(n - 1.001, (x - first) / root.column)), i = Math.floor(at), k = at - i
                const y = Math.round(root.depth(root.warmth[i] + (root.warmth[i + 1] - root.warmth[i]) * k * k * (3 - 2 * k)) / 3) * 3
                ctx.fillStyle = Qt.alpha(theme.accent, 0.13)
                for (let down = y + 6; down < foot; down += 3) if ((x + down) / 3 % 2 === 0 && (down - y < 14 || x / 3 % 2 === 0)) ctx.fillRect(x, down, 3, 3)
                ctx.fillStyle = theme.accent
                ctx.fillRect(x, y, 3, 3)
            }
        }
    }
    Repeater {
        model: root.hours
        Item {
            id: hour
            required property var modelData
            required property int index
            x: index * root.column
            width: root.column
            height: root.height
            Label {
                width: parent.width
                horizontalAlignment: Text.AlignHCenter
                font.pixelSize: root.tv ? 14 : 11
                // Every other one has the room to be this large.
                visible: !root.tv || hour.index % 2 === 0
                opacity: root.fromNow && hour.index === 0 ? 1 : 0.7
                color: root.fromNow && hour.index === 0 ? theme.accent : theme.foreground
                text: root.fromNow && hour.index === 0 ? qsTr("Now") : root.clock(hour.modelData.time)
            }
            PixelIcon { visible: hour.modelData.code !== undefined; anchors.horizontalCenter: parent.horizontalCenter; y: 20; picture: "weather_" + Garden.picture(hour.modelData.code, hour.modelData.light === false) }
            Label {
                width: parent.width
                horizontalAlignment: Text.AlignHCenter
                y: root.depth(hour.modelData.temperature) - (root.tv ? 27 : 24)
                text: Garden.degrees(hour.modelData.temperature, weather.imperial).toLocaleString(Qt.locale(), "f", 0) + "°"
                font.pixelSize: root.tv ? 17 : 13
            }
            Label {
                width: parent.width
                horizontalAlignment: Text.AlignHCenter
                y: 140 - root.lift
                visible: hour.modelData.chance >= 10
                text: qsTr("%1%").arg(Math.round(hour.modelData.chance).toLocaleString(Qt.locale(), "f", 0))
                font.pixelSize: root.tv ? 14 : 11
                color: "#5f9fd0"
            }
        }
    }
}
