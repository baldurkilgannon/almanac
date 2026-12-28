import QtQuick
import QtQuick.Controls
import "Garden.js" as Garden
import "Outdoors.js" as Outdoors

// Part of a day from left to right: the temperature as a line, the chance of rain
// as columns, stretches of time behind them, and jobs as bars underneath.
Item {
    id: root

    property real from: 0
    property real to: 0
    property real now: 0
    // The sun's times; before and after them it is darker.
    property real rise: 0
    property real set: 0
    property var hours: []
    property var bands: []  // { from, to, color, label }
    property var jobs: []   // { from, to, label }
    readonly property real perHour: to > from ? width / ((to - from) / 3600000) : 0
    readonly property var shown: hours.filter(h => h.time >= from && h.time <= to)
    readonly property int tick: perHour > 44 ? 1 : perHour > 22 ? 2 : 3
    readonly property int field: 116
    // A label can be longer than its bar, and near the end it starts further left.
    readonly property var bars: {
        const wide = label => label.length * 7 + 18, list = jobs.filter(j => j.to > from && j.from < to).map(j => {
            const left = Math.max(0, x_(j.from)), right = Math.min(width, x_(j.to)), text = Math.max(0, Math.min(left, width - wide(j.label)))
            return { job: j, left: left, right: right, text: text, from: Math.min(left, text), to: Math.max(right, text + wide(j.label)) }
        })
        return Outdoors.rows(list.sort((a, b) => a.from - b.from))
    }
    readonly property int rowsUsed: bars.reduce((most, b) => Math.max(most, b.row + 1), 0)

    function x_(ms) { return to > from ? (ms - from) / (to - from) * width : 0 }

    implicitHeight: field + 24 + (rowsUsed ? rowsUsed * 26 + 6 : 0)
    clip: true

    Repeater {
        model: root.bands
        Rectangle {
            required property var modelData
            x: Math.max(0, root.x_(modelData.from))
            width: Math.max(0, Math.min(root.width, root.x_(modelData.to)) - x)
            height: root.field
            color: Qt.alpha(modelData.color, 0.22)
            Rectangle { width: parent.width; height: 3; color: parent.modelData.color }
            Label {
                x: 5
                y: 6
                width: parent.width - 8
                elide: Text.ElideRight
                visible: width > 34
                font.pixelSize: 11
                text: parent.modelData.label
            }
        }
    }
    Canvas {
        id: plot
        width: parent.width
        height: root.field
        readonly property var ready: visible && win.foreground && [root.shown, root.rise, root.set, root.from, width, theme.accent, theme.foreground, look.style]
        onReadyChanged: if (ready) requestPaint()
        onPaint: {
            const ctx = getContext("2d"), pixel = look.style === "pixel", list = root.shown
            ctx.reset()
            if (root.rise > 0 && root.set > 0) {
                ctx.fillStyle = Qt.alpha("black", theme.light ? 0.08 : 0.28)
                ctx.fillRect(0, 0, root.x_(root.rise), height)
                ctx.fillRect(root.x_(root.set), 0, width - root.x_(root.set), height)
            }
            ctx.fillStyle = Qt.alpha(theme.foreground, 0.3)
            ctx.fillRect(0, height - 1, width, 1)
            for (const h of list) if (h.chance >= 10) {
                const high = Math.round(h.chance / 100 * 27 / 3) * 3, wide = Math.max(3, root.perHour * 0.5)
                ctx.fillStyle = Qt.alpha("#5f9fd0", 0.55)
                ctx.fillRect(root.x_(h.time) - wide / 2, height - high, wide, high)
            }
            if (list.length < 2) return
            const warm = list.map(h => h.temperature), top = Math.max(...warm), low = Math.min(...warm), gap = Math.max(4, top - low)
            const y = t => 68 + 28 * (((top + low) / 2 - t) / gap)
            ctx.strokeStyle = ctx.fillStyle = theme.accent
            if (!pixel) {
                ctx.lineWidth = 2
                ctx.lineJoin = "round"
                list.forEach(h => ctx.lineTo(root.x_(h.time), y(h.temperature)))
                ctx.stroke()
                return
            }
            for (let i = 0; i + 1 < list.length; ++i)
                for (let x = Math.ceil(root.x_(list[i].time) / 3) * 3, end = root.x_(list[i + 1].time), start = root.x_(list[i].time); x < end; x += 3)
                    ctx.fillRect(x, Math.round(y(warm[i] + (warm[i + 1] - warm[i]) * (x - start) / (end - start)) / 3) * 3, 3, 3)
        }
    }
    Repeater {
        model: root.shown.filter(h => h.time % (root.tick * 3600000) === 0)
        Item {
            id: hour
            required property var modelData
            readonly property real middle: root.x_(modelData.time)
            Label {
                x: Math.max(0, Math.min(root.width - width, hour.middle - width / 2))
                y: root.field + 5
                font.pixelSize: 11
                opacity: 0.7
                text: translator.language ? weather.clock(hour.modelData.time).replace(/[:.]00/, "") : ""
            }
            Label {
                x: Math.max(0, Math.min(root.width - width, hour.middle - width / 2))
                y: 28
                font.pixelSize: 11
                text: Garden.degrees(hour.modelData.temperature, weather.imperial).toLocaleString(Qt.locale(), "f", 0) + "°"
            }
        }
    }
    Repeater {
        model: root.bars
        Item {
            id: bar
            required property var modelData
            y: root.field + 28 + modelData.row * 26
            Rectangle { x: bar.modelData.left; width: Math.max(4, bar.modelData.right - x); height: 22; radius: look.style === "pixel" ? 0 : 4; color: Qt.alpha(theme.accent, 0.3) }
            Rectangle { x: bar.modelData.left; width: 3; height: 22; color: theme.accent }
            Label { x: bar.modelData.text + 9; height: 22; verticalAlignment: Text.AlignVCenter; font.pixelSize: 12; text: bar.modelData.job.label }
        }
    }
    Rectangle {
        visible: root.now > root.from && root.now < root.to
        x: root.x_(root.now) - 1
        width: 2
        height: root.height
        color: theme.foreground
        opacity: 0.8
    }
}
