import QtQuick
import QtQuick.Controls
import "Year.js" as Year
import "Moon.js" as Moon

// The year as a wheel, from the winter solstice at the top and round with the
// clock: the eight turning points on the rim, a hand where the Sun is today.
Item {
    id: root

    required property real now
    required property var points
    required property var names
    property string chosen
    signal picked(string key)

    readonly property real middle: width / 2
    readonly property real rim: width / 2 - 58
    readonly property color ink: theme.foreground
    readonly property color hand: theme.accent
    // Winter, spring, summer, autumn, a quarter each about its own solstice or equinox.
    readonly property var seasons: ["#5f9fd0", "#8aa864", "#d0a84a", "#c96f4a"]
    readonly property bool south: points[0].key === "litha"

    function at(sun, r) {
        const a = (sun - 270 - 90) * Math.PI / 180
        return Qt.point(middle + Math.cos(a) * r, middle + Math.sin(a) * r)
    }

    onNowChanged: canvas.requestPaint()
    onPointsChanged: canvas.requestPaint()
    onChosenChanged: canvas.requestPaint()
    onInkChanged: canvas.requestPaint()
    onHandChanged: canvas.requestPaint()

    Canvas {
        id: canvas
        anchors.fill: parent
        onPaint: {
            const ctx = getContext("2d"), c = root.middle, r = root.rim
            ctx.reset()
            for (let i = 0; i < 4; ++i) {
                const from = (i * 90 - 45 - 90) * Math.PI / 180
                ctx.fillStyle = Qt.alpha(root.seasons[root.south ? (i + 2) % 4 : i], 0.32)
                ctx.beginPath()
                ctx.arc(c, c, r, from, from + Math.PI / 2, false)
                ctx.arc(c, c, r * 0.8, from + Math.PI / 2, from, true)
                ctx.fill()
            }
            ctx.strokeStyle = Qt.alpha(root.ink, 0.4)
            ctx.lineWidth = 1
            for (const ring of [r, r * 0.8]) {
                ctx.beginPath()
                ctx.arc(c, c, ring, 0, Math.PI * 2)
                ctx.stroke()
            }
            for (const point of root.points) {
                const on = point.key === root.chosen
                const p = root.at(point.sun, r * 0.8), q = root.at(point.sun, 0)
                ctx.strokeStyle = on ? root.hand : Qt.alpha(root.ink, point.solar ? 0.3 : 0.14)
                ctx.beginPath()
                ctx.moveTo(p.x, p.y)
                ctx.lineTo(q.x, q.y)
                ctx.stroke()
                const d = root.at(point.sun, r * 0.9), size = point.solar ? 6 : 4.5
                ctx.fillStyle = on ? root.hand : root.ink
                ctx.fillRect(Math.round(d.x - size), Math.round(d.y - size), size * 2, size * 2)
            }
            const sun = Moon.position(root.now).sun, tip = root.at(sun, r * 0.76)
            ctx.strokeStyle = root.hand
            ctx.lineWidth = 3
            ctx.beginPath()
            ctx.moveTo(c, c)
            ctx.lineTo(tip.x, tip.y)
            ctx.stroke()
            ctx.fillStyle = root.hand
            ctx.fillRect(c - 5, c - 5, 10, 10)
        }
    }

    Repeater {
        model: root.points
        Item {
            id: name
            required property var modelData
            readonly property point spot: root.at(modelData.sun, root.rim + 14)
            readonly property real aside: (spot.x - root.middle) / root.rim
            objectName: "wheel." + modelData.key
            width: Math.max(44, label.implicitWidth + 8)
            height: 26
            // Names stand clear of the rim on whichever side they are.
            x: aside > 0.3 ? spot.x - 10 : aside < -0.3 ? spot.x - width + 10 : spot.x - width / 2
            y: spot.y - height / 2
            Label {
                id: label
                anchors.centerIn: parent
                text: root.names[name.modelData.key].name
                color: name.modelData.key === root.chosen || hover.hovered ? theme.accent : theme.foreground
                font.pixelSize: 13
            }
            HoverHandler { id: hover; cursorShape: Qt.PointingHandCursor }
            TapHandler { onTapped: root.picked(name.modelData.key) }
        }
    }
}
