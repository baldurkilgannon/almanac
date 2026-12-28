import QtQuick

// A made-up chart drawn the way the horoscope plugin's Wheel.qml draws one, to
// show what its settings look like. The colors are the plugin's.
Canvas {
    id: root

    property bool elementColors: false
    property bool lines: true
    readonly property color ink: theme.foreground
    readonly property color hard: theme.colors.red || "#d05050"
    readonly property color easy: theme.accent
    readonly property var elements: ["#e0705a", "#8aa864", "#d0a84a", "#5f9fd0"]
    readonly property var planets: [12, 46, 73, 131, 168, 193, 226, 251, 312, 342]

    onElementColorsChanged: requestPaint()
    onLinesChanged: requestPaint()
    onInkChanged: requestPaint()
    onEasyChanged: requestPaint()
    onHardChanged: requestPaint()

    onPaint: {
        const ctx = getContext("2d")
        ctx.reset()
        const c = width / 2, outer = c - 1, inner = outer * 0.84, web = outer * 0.55
        const at = (lon, r) => [c + Math.cos((180 + lon) * Math.PI / 180) * r, c - Math.sin((180 + lon) * Math.PI / 180) * r]
        const line = (p, q, color) => {
            ctx.strokeStyle = color
            ctx.beginPath()
            ctx.moveTo(p[0], p[1])
            ctx.lineTo(q[0], q[1])
            ctx.stroke()
        }
        for (let i = 0; root.elementColors && i < 12; ++i) {
            const from = -(180 + i * 30) * Math.PI / 180, to = from - Math.PI / 6
            ctx.fillStyle = Qt.alpha(root.elements[i % 4], 0.22)
            ctx.beginPath()
            ctx.arc(c, c, outer, from, to, true)
            ctx.arc(c, c, inner, to, from, false)
            ctx.fill()
        }
        ctx.lineWidth = 1
        ctx.strokeStyle = Qt.alpha(root.ink, 0.4)
        for (const r of [outer, inner, web]) {
            ctx.beginPath()
            ctx.arc(c, c, r, 0, Math.PI * 2)
            ctx.stroke()
        }
        for (let i = 0; i < 12; ++i) {
            line(at(i * 30, inner), at(i * 30, outer), Qt.alpha(root.ink, 0.4))
            line(at(i * 30, web), at(i * 30, inner), Qt.alpha(root.ink, 0.12))
        }
        for (let i = 0; root.lines && i < planets.length; ++i)
            for (let j = i + 1; j < planets.length; ++j) {
                const apart = Math.abs(((planets[i] - planets[j]) % 360 + 540) % 360 - 180)
                for (const [angle, color] of [[60, root.easy], [90, root.hard], [120, root.easy], [180, root.hard]])
                    if (Math.abs(apart - angle) < 6)
                        line(at(planets[i], web), at(planets[j], web), Qt.alpha(color, 0.6))
            }
        ctx.fillStyle = root.ink
        for (const lon of planets) {
            const p = at(lon, outer * 0.69)
            ctx.beginPath()
            ctx.arc(p[0], p[1], outer * 0.028, 0, Math.PI * 2)
            ctx.fill()
        }
    }
}
