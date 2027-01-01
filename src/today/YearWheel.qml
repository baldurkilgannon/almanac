import QtQuick
import QtQuick.Controls
import "Moon.js" as Moon

// The year as a wheel, from the winter solstice at the top and round with the
// clock: the eight turning points on the rim, a hand where the Sun is today.
Item {
    id: root

    required property real now
    required property var points
    required property var names
    property string chosen
    // On a television: smaller with larger names, which reach past it at the sides.
    property bool tv: false
    signal picked(string key)

    readonly property real middle: width / 2
    readonly property real rim: tv ? 66 : width / 2 - 58
    readonly property color ink: theme.foreground
    readonly property color hand: theme.accent
    // Winter, spring, summer, autumn, a quarter each about its own solstice or equinox.
    readonly property var seasons: ["#5f9fd0", "#8aa864", "#d0a84a", "#c96f4a"]
    readonly property bool south: points[0].key === "litha"

    function at(sun, r) {
        const a = (sun - 270 - 90) * Math.PI / 180
        return Qt.point(middle + Math.cos(a) * r, middle + Math.sin(a) * r)
    }

    // Drawn as the style draws boxes: in squares, engraved, rounded, or plain.
    readonly property string style: look.style === "desktop" ? (theme.radius > 0 ? "soft" : "plain") : look.style

    Canvas {
        id: canvas
        objectName: "wheelFace"
        readonly property var ready: visible && win.foreground && [root.now, root.points, root.chosen, root.ink, root.hand, root.style, theme.background]
        onReadyChanged: if (ready) requestPaint()
        anchors.fill: parent

        function season(i) { return root.seasons[root.south ? (i + 2) % 4 : i % 4] }
        function pixels(ctx, c, r, sun) {
            const size = 3, half = Math.ceil(c / size), inner = r * 0.8
            const block = (x, y) => ctx.fillRect(Math.round(c / size + x) * size, Math.round(c / size + y) * size, size, size)
            for (let y = -half; y <= half; ++y) for (let x = -half; x <= half; ++x) {
                const far = Math.sqrt(x * x + y * y) * size
                if (far > r) continue
                // Quarters from the top, each about its own solstice or equinox.
                const turn = (Math.atan2(x, -y) * 180 / Math.PI + 405) % 360, tone = season(Math.floor(turn / 90))
                if (far > r - size || far <= inner && far > inner - size) ctx.fillStyle = Qt.alpha(root.ink, 0.55)
                else if (far > inner) {
                    // Lit from the upper left, with the light and dark halves in halftone.
                    const lit = -(x + y) * size / (r * 1.4) + ((x + y) % 2 ? 0.3 : -0.3)
                    ctx.fillStyle = Qt.alpha(lit > 0.45 ? Qt.lighter(tone, 1.25) : lit < -0.45 ? Qt.darker(tone, 1.35) : tone, 0.62)
                } else {
                    // The color fades towards the middle, one square in four, then one in eight.
                    const faint = far > r * 0.55 ? x % 2 === 0 && y % 2 === 0 : x % 4 === 0 && y % 4 === 0 || (x + 2) % 4 === 0 && (y + 2) % 4 === 0
                    if (!faint || far < r * 0.22) continue
                    ctx.fillStyle = Qt.alpha(tone, 0.26)
                }
                block(x, y)
            }
            const line = (angle, from, to, wide, gap) => {
                const a = (angle - 270) * Math.PI / 180, dx = Math.sin(a), dy = -Math.cos(a)
                for (let k = from / size; k <= to / size; k += gap)
                    for (let w = 0; w < wide; ++w) block(Math.round(dx * k) + (Math.abs(dy) > Math.abs(dx) ? w : 0), Math.round(dy * k) + (Math.abs(dy) > Math.abs(dx) ? 0 : w))
            }
            for (const point of root.points) {
                const on = point.key === root.chosen, a = (point.sun - 270) * Math.PI / 180
                ctx.fillStyle = on ? root.hand : Qt.alpha(root.ink, point.solar ? 0.45 : 0.25)
                line(point.sun, 15, inner - 9, 1, on ? 1 : 3)
                const x = Math.round(Math.sin(a) * r * 0.9 / size), y = Math.round(-Math.cos(a) * r * 0.9 / size), reach = point.solar ? 3 : 2
                // A cut stone: a diamond with a dark rim.
                for (let v = -reach - 1; v <= reach + 1; ++v) for (let u = -reach - 1; u <= reach + 1; ++u) {
                    const d = Math.abs(u) + Math.abs(v)
                    if (d > reach + 1) continue
                    ctx.fillStyle = d > reach ? theme.background : u + v < 0 ? Qt.lighter(on ? root.hand : root.ink, 1.12) : on ? root.hand : root.ink
                    block(x + u, y + v)
                }
            }
            ctx.fillStyle = root.hand
            line(sun, 0, r * 0.72, 2, 1)
            for (let v = -3; v <= 3; ++v) for (let u = -3; u <= 3; ++u) if (Math.abs(u) + Math.abs(v) < 5) {
                ctx.fillStyle = Math.abs(u) + Math.abs(v) > 3 ? theme.background : u + v < 0 ? Qt.lighter(root.hand, 1.15) : root.hand
                block(u, v)
            }
        }
        function drawn(ctx, c, r, sun) {
            const soft = root.style === "soft", paper = root.style === "paper", inner = r * 0.8
            const arc = (radius, from, to) => { ctx.beginPath(); ctx.arc(c, c, radius, from, to); ctx.stroke() }
            const line = (angle, from, to) => {
                const p = root.at(angle, from), q = root.at(angle, to)
                ctx.beginPath(); ctx.moveTo(p.x, p.y); ctx.lineTo(q.x, q.y); ctx.stroke()
            }
            for (let i = 0; i < 4; ++i) {
                const from = (i * 90 - 135) * Math.PI / 180, to = from + Math.PI / 2
                ctx.strokeStyle = Qt.alpha(season(i), soft ? 0.55 : 0.4)
                if (paper) {
                    // Hatched as in a woodcut, closer together from season to season.
                    ctx.lineWidth = 1
                    ctx.strokeStyle = Qt.alpha(Qt.tint(root.ink, Qt.alpha(season(i), 0.6)), 0.85)
                    const step = [1.5, 2.25, 3, 2][i]
                    for (let a = i * 90 - 45 + step / 2; a < i * 90 + 45; a += step) line(a + 270, inner + 3, r - 3)
                } else {
                    // Rounded ends need room between the seasons.
                    const gap = soft ? 0.11 : 0.012
                    ctx.lineCap = soft ? "round" : "butt"
                    ctx.lineWidth = soft ? r * 0.17 : r * 0.12
                    arc(r * 0.9, from + gap, to - gap)
                }
            }
            ctx.lineCap = soft ? "round" : "butt"
            ctx.lineWidth = 1
            ctx.strokeStyle = Qt.alpha(root.ink, 0.7)
            if (paper) for (const ring of [r + 3, r, inner, inner - 3]) arc(ring, 0, Math.PI * 2)
            for (const point of root.points) {
                const on = point.key === root.chosen, d = root.at(point.sun, r * 0.9), size = point.solar ? 6.5 : 5
                ctx.strokeStyle = on ? root.hand : Qt.alpha(root.ink, point.solar ? 0.3 : 0.14)
                ctx.lineWidth = on && soft ? 2 : 1
                line(point.sun, soft ? 18 : 0, inner - (soft ? 8 : paper ? 3 : 0))
                ctx.fillStyle = on ? root.hand : paper ? theme.background : root.ink
                ctx.strokeStyle = on ? root.hand : root.ink
                ctx.lineWidth = 1.5
                ctx.beginPath()
                if (paper) {
                    ctx.moveTo(d.x, d.y - size - 2); ctx.lineTo(d.x + size + 2, d.y); ctx.lineTo(d.x, d.y + size + 2); ctx.lineTo(d.x - size - 2, d.y)
                    ctx.closePath()
                } else ctx.arc(d.x, d.y, soft ? size : size - 1, 0, Math.PI * 2)
                ctx.fill()
                if (paper) ctx.stroke()
            }
            ctx.strokeStyle = ctx.fillStyle = root.hand
            const tip = root.at(sun, r * 0.74)
            if (paper) {
                // A long arrowhead, like a clock's.
                const a = root.at(sun + 90, 4), b = root.at(sun - 90, 4)
                ctx.beginPath(); ctx.moveTo(a.x, a.y); ctx.lineTo(tip.x, tip.y); ctx.lineTo(b.x, b.y); ctx.closePath(); ctx.fill()
            } else {
                ctx.lineWidth = soft ? 6 : 2
                line(sun, 0, r * 0.72)
            }
            ctx.beginPath(); ctx.arc(c, c, soft ? 10 : 6, 0, Math.PI * 2); ctx.fill()
            if (!soft) return
            ctx.fillStyle = theme.background
            ctx.beginPath(); ctx.arc(c, c, 4, 0, Math.PI * 2); ctx.fill()
        }
        onPaint: {
            const ctx = getContext("2d"), sun = Moon.position(root.now).sun
            ctx.reset()
            if (root.style === "pixel") pixels(ctx, root.middle, root.rim, sun)
            else drawn(ctx, root.middle, root.rim, sun)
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
                font.pixelSize: root.tv ? 14 : 13
            }
            HoverHandler { id: hover; cursorShape: Qt.PointingHandCursor }
            TapHandler { onTapped: root.picked(name.modelData.key) }
        }
    }
}
