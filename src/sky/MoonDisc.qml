import QtQuick
import "Moon.js" as Moon

// The Moon as it is lit at a moment, seen from the north or the south.
Canvas {
    required property real now
    property bool south: false
    readonly property real phase: Moon.phase(now)
    onPhaseChanged: requestPaint()
    readonly property color ink: theme.foreground
    onSouthChanged: requestPaint()
    onInkChanged: requestPaint()
    onPaint: {
        const ctx = getContext("2d")
        ctx.reset()
        const c = width / 2, r = c - 4
        ctx.translate(c, c)
        // Waning is waxing in the mirror.
        const grown = Math.min(phase, 1 - phase), edge = Math.cos(2 * Math.PI * grown)
        ctx.scale(south !== phase > 0.5 ? -1 : 1, 1)
        ctx.fillStyle = Qt.alpha(ink, 0.12)
        ctx.beginPath()
        ctx.arc(0, 0, r, 0, Math.PI * 2)
        ctx.fill()
        ctx.fillStyle = ink
        ctx.beginPath()
        for (let i = 0; i <= 60; ++i) {
            const a = -Math.PI / 2 + i * Math.PI / 60
            ctx.lineTo(Math.cos(a) * r, Math.sin(a) * r)
        }
        for (let i = 60; i >= 0; --i) {
            const a = -Math.PI / 2 + i * Math.PI / 60
            ctx.lineTo(Math.cos(a) * r * edge, Math.sin(a) * r)
        }
        ctx.fill()
    }
}
