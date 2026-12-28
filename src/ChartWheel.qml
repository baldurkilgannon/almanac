import QtQuick
import "Glyphs.js" as Glyphs
import "astro/Chart.mjs" as Chart

// A birth chart as a wheel, drawn as the horoscope plugin does: signs outside,
// planets inside, aspects across. The first house starts at nine o'clock and the
// zodiac runs anticlockwise. With another chart, that one's planets take a ring
// of their own outside, and the lines run between the two.
Item {
    id: root

    required property var chart
    property var other: null
    property bool elementColors: false
    property bool lines: true
    readonly property color ink: theme.foreground
    readonly property color easy: theme.accent
    readonly property color hard: theme.colors.red || "#d05050"
    readonly property var elements: ["#e0705a", "#8aa864", "#d0a84a", "#5f9fd0"]
    readonly property real outer: width / 2 - 1
    readonly property real inner: outer * 0.85
    readonly property real orbit: outer * (other ? 0.57 : 0.7)
    readonly property real otherOrbit: outer * 0.75
    readonly property real web: outer * (other ? 0.45 : 0.55)
    readonly property real start: chart.timeKnown ? chart.ascendant : chart.firstHouse * 30
    readonly property var placed: spread(chart.planets, other ? 12 : 10)
    readonly property var otherPlaced: other ? spread(other.planets, 9) : []

    function at(lon, r) {
        const a = (180 + lon - start) * Math.PI / 180
        return Qt.point(width / 2 + Math.cos(a) * r, height / 2 - Math.sin(a) * r)
    }
    // Planets that share a spot are nudged apart so each can be read; the tick
    // still marks the true place.
    function spread(planets, least) {
        const list = planets.map(p => ({ body: p.body, lon: p.lon, shown: p.lon }))
        for (let pass = 0; pass < 60; ++pass) {
            list.sort((a, b) => a.shown - b.shown)
            let moved = false
            for (let i = 0; i < list.length; ++i) {
                const a = list[i], b = list[(i + 1) % list.length], gap = ((b.shown - a.shown) % 360 + 360) % 360
                if (gap >= least - 0.01) continue
                a.shown -= (least - gap) / 2
                b.shown += (least - gap) / 2
                moved = true
            }
            if (!moved) break
        }
        return list
    }

    onChartChanged: canvas.requestPaint()
    onOtherChanged: canvas.requestPaint()
    onInkChanged: canvas.requestPaint()
    onEasyChanged: canvas.requestPaint()
    onElementColorsChanged: canvas.requestPaint()
    onLinesChanged: canvas.requestPaint()

    Canvas {
        id: canvas
        anchors.fill: parent
        onPaint: {
            const ctx = getContext("2d"), c = width / 2
            ctx.reset()
            const line = (p, q, color) => {
                ctx.strokeStyle = color
                ctx.beginPath()
                ctx.moveTo(p.x, p.y)
                ctx.lineTo(q.x, q.y)
                ctx.stroke()
            }
            for (let s = 0; root.elementColors && s < 12; ++s) {
                const from = -(180 + s * 30 - root.start) * Math.PI / 180, to = from - Math.PI / 6
                ctx.fillStyle = Qt.alpha(root.elements[s % 4], 0.22)
                ctx.beginPath()
                ctx.arc(c, c, root.outer, from, to, true)
                ctx.arc(c, c, root.inner, to, from, false)
                ctx.fill()
            }
            ctx.lineWidth = 1
            ctx.strokeStyle = Qt.alpha(root.ink, 0.35)
            for (const r of [root.outer, root.inner, root.web].concat(root.other ? [root.outer * 0.66] : [])) {
                ctx.beginPath()
                ctx.arc(c, c, r, 0, Math.PI * 2)
                ctx.stroke()
            }
            for (let i = 0; i < 12; ++i) {
                line(root.at(i * 30, root.inner), root.at(i * 30, root.outer), Qt.alpha(root.ink, 0.35))
                line(root.at(i * 30, root.web), root.at(i * 30, root.inner), Qt.alpha(root.ink, 0.1))
            }
            const mine = root.chart.planets, theirs = root.other ? root.other.planets : mine
            for (let i = 0; root.lines && i < mine.length; ++i)
                for (let j = root.other ? 0 : i + 1; j < theirs.length; ++j) {
                    const a = Chart.aspectBetween(mine[i].lon, theirs[j].lon)
                    // Between two people the slow planets say little: everyone of an age shares them.
                    if (a.tone === "meet" || a.orb > (root.other ? 4 : 5) || (root.other && (i > 6 || j > 6))) continue
                    line(root.at(mine[i].lon, root.web), root.at(theirs[j].lon, root.web),
                         Qt.alpha(a.tone === "flow" ? root.easy : root.hard, 0.15 + 0.5 * (1 - a.orb / 5)))
                }
            const tick = (p, edge, spot, color) => {
                line(root.at(p.lon, edge), root.at(p.lon, edge * 0.95), color)
                line(root.at(p.lon, edge * 0.95), root.at(p.shown, spot * 1.09), Qt.alpha(color, 0.35))
            }
            for (const p of root.placed) tick(p, root.other ? root.outer * 0.66 : root.inner, root.orbit, root.ink)
            for (const p of root.otherPlaced) tick(p, root.inner, root.otherOrbit, root.easy)
            if (root.chart.timeKnown) {
                ctx.lineWidth = 2
                line(root.at(root.chart.ascendant, root.web), root.at(root.chart.ascendant, root.outer), root.easy)
                ctx.lineWidth = 1
                line(root.at(root.chart.midheaven, root.web), root.at(root.chart.midheaven, root.inner), root.easy)
            }
        }
    }

    component Glyph: Text {
        property point spot
        x: spot.x - width / 2
        y: spot.y - height / 2
        textFormat: Text.PlainText
        font.pixelSize: Math.max(8, root.outer * 0.12)
    }
    Repeater {
        model: 12
        Glyph {
            required property int index
            spot: root.at(index * 30 + 15, (root.outer + root.inner) / 2)
            text: Glyphs.SIGNS[index]
            font.family: Glyphs.FONT
            font.pixelSize: Math.max(8, root.outer * 0.1)
            color: root.elementColors ? root.elements[index % 4] : root.ink
        }
    }
    Repeater {
        model: root.placed
        Glyph {
            required property var modelData
            spot: root.at(modelData.shown, root.orbit)
            text: Glyphs.BODY[modelData.body]
            font.family: Glyphs.bodyFont(modelData.body)
            color: root.ink
        }
    }
    Repeater {
        model: root.otherPlaced
        Glyph {
            required property var modelData
            spot: root.at(modelData.shown, root.otherOrbit)
            text: Glyphs.BODY[modelData.body]
            font.family: Glyphs.bodyFont(modelData.body)
            color: root.easy
        }
    }
}
