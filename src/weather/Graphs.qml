import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// The days ahead side by side, and under them every hour as graphs on the same
// scale of time. Pointing at an hour puts its numbers beside the names.
ColumnLayout {
    id: root
    objectName: "graphs"

    readonly property var days: weather.days
    readonly property var hours: weather.hours
    readonly property bool imperial: weather.imperial
    readonly property real from: days.length ? days[0].date : 0
    readonly property real to: days.length ? days[days.length - 1].date + 86400000 : 0
    readonly property real column: days.length ? width / days.length : 0
    // Millimetres in the coming week, if all of it is known.
    readonly property real week: days.length < 7 ? NaN : days.slice(0, 7).reduce((sum, d) => sum + (d.rain === undefined ? NaN : d.rain), 0)
    readonly property real wall: weather.days, weather.wall(win.minute)
    readonly property real last: hours.length ? hours[hours.length - 1].time : 0

    // The hour pointed at, or the one we are in, or the first a source starts with.
    property real pointed: 0
    readonly property real thisHour: Math.floor(wall / 3600000) * 3600000
    readonly property var hour: {
        const time = pointed || thisHour
        return hours.find(h => h.time >= time) || ({})
    }
    // Rain since midnight, when every hour of the day so far is known.
    readonly property real soFar: {
        if (!hour.time) return NaN
        const midnight = Math.floor(hour.time / 86400000) * 86400000, day = hours.filter(h => h.time >= midnight && h.time <= hour.time)
        return day[0].time === midnight ? day.reduce((sum, h) => sum + (h.rain === undefined ? NaN : h.rain), 0) : NaN
    }
    // The dark hours, as stretches of time.
    readonly property var nights: {
        const list = []
        for (const h of hours) if (h.light === false) {
            const before = list[list.length - 1]
            if (before && before.to === h.time) before.to += 3600000
            else list.push({ from: h.time, to: h.time + 3600000 })
        }
        return list
    }

    // The strips' colors: the accent for what matters most in a graph, blue for
    // water, and the text's own, fainter, for the rest.
    readonly property color blue: "#5f9fd0"
    readonly property color faint: Qt.alpha(theme.foreground, 0.4)

    function x_(ms) { return to > from ? (ms - from) / (to - from) * width : 0 }
    function number(value, digits) { return value.toLocaleString(Qt.locale(), "f", digits || 0) }
    function warm(celsius) { return imperial ? celsius * 9 / 5 + 32 : celsius }
    function water(mm) { return imperial ? mm / 25.4 : mm }
    function speed(kmh) { return imperial ? kmh / 1.609344 : kmh }
    function weight(hpa) { return imperial ? hpa / 33.8639 : hpa }
    function same(value) { return value }
    function rain(mm) { return imperial ? qsTr("%1 in").arg(number(water(mm), 2)) : qsTr("%1 mm").arg(number(mm, 1)) }
    function sum(mm) { return isFinite(mm) ? rain(mm) : "–" }
    function day(ms, format) { return translator.language ? weather.dayName(ms, format) : "" }

    spacing: 14

    RowLayout {
        Layout.fillWidth: true
        spacing: 24
        Title { text: qsTr("The days ahead, hour by hour"); small: true }
        Label {
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignRight
            wrapMode: Text.Wrap
            font.pixelSize: 12
            opacity: 0.7
            visible: isFinite(weather.rainBefore) || root.week === root.week
            text: qsTr("Rain: last week %1, coming week %2").arg(root.sum(weather.rainBefore)).arg(root.sum(root.week))
        }
    }
    DayStrip { Layout.fillWidth: true; days: root.days }

    // Which hour the numbers are of.
    Label {
        objectName: "graphHour"
        visible: root.hours.length > 1
        Layout.fillWidth: true
        horizontalAlignment: Text.AlignLeft
        color: theme.accent
        text: root.hour.time ? [root.day(root.hour.time, "dddd d MMMM"), root.pointed || root.hour.time !== root.thisHour ? weather.clock(root.hour.time) : qsTr("Now"), dayWeather.words(root.hour.code)].filter(s => !!s).join("  ·  ") : ""
    }

    // Some measures of one kind on one scale. Each of `series` is
    // { key, name, color, kind: "line", "dots", "area" or "bar" }, and those with
    // `mark` have a value written at each day's "most", "least" or "noon".
    component Graph: ColumnLayout {
        id: graph

        property var series: []
        property int tall: 84
        property int digits: 0
        property string unit: ""
        // What follows a value written on the graph, where a unit is too long.
        property string sign: ""
        property var turn: root.same
        // The scale at least covers `least`, and never goes under `floor`.
        property real floor: -Infinity
        property real least: 1
        property var scale: null
        property bool arrows: false
        property string extra: ""
        // All that `extra` may say.
        property var extras: []

        readonly property var known: series.filter(s => root.hours.some(h => h[s.key] !== undefined))
        readonly property var span: {
            if (scale) return scale
            let low = Infinity, high = -Infinity
            for (const s of known) for (const h of root.hours) if (h[s.key] !== undefined) {
                const value = turn(h[s.key])
                low = Math.min(low, value)
                high = Math.max(high, value)
            }
            if (floor > -Infinity) low = floor
            if (!(high - low >= least)) {
                const middle = (high + low) / 2
                if (floor === -Infinity) low = middle - least / 2
                high = low + least
            }
            return { low: low, high: high }
        }
        function told(key, hour) { return hour[key] === undefined ? "–" : unit.arg(root.number(turn(hour[key]), digits)) }
        // As wide as the widest of some texts, so that nothing moves as they take turns.
        function room(texts) { return Math.ceil(Array.from(new Set(texts)).reduce((most, text) => Math.max(most, metrics.advanceWidth(text)), 0)) + 1 }
        // Room for a value over the highest point, and under the lowest.
        readonly property int head: 18
        readonly property int base: tall - (series.some(s => s.mark === "least") ? 18 : 4)
        function y_(value) { return base - (base - head) * (value - span.low) / (span.high - span.low) }

        readonly property var marks: {
            const list = []
            for (const s of known) if (s.mark) for (const day of root.days) {
                const own = root.hours.filter(h => h.time >= day.date && h.time < day.date + 86400000 && h[s.key] !== undefined)
                const noon = own.find(h => h.time === day.date + 43200000)
                if (!own.length || s.mark === "noon" && !noon) continue
                const at = s.mark === "noon" ? noon : own.reduce((best, h) => (s.mark === "most" ? h[s.key] > best[s.key] : h[s.key] < best[s.key]) ? h : best)
                const text = root.number(turn(at[s.key]), digits)
                // A dry or calm day needs no nought.
                if (s.mark === "most" && !(at[s.key] > 0) && floor === 0) continue
                list.push({ x: root.x_(at.time), y: y_(turn(at[s.key])), text: text + sign, under: s.mark === "least", main: s.kind !== "line" || s.color === theme.accent, from: root.x_(day.date) })
            }
            return list
        }

        visible: known.length > 0
        Layout.fillWidth: true
        spacing: 2

        FontMetrics { id: metrics; font: sample.font }
        Flow {
            Layout.fillWidth: true
            spacing: 18
            Label { id: sample; visible: false; font.pixelSize: 11 }
            Repeater {
                model: graph.known
                Row {
                    id: name
                    readonly property bool legend: true
                    required property var modelData
                    spacing: 7
                    Row {
                        anchors.verticalCenter: parent.verticalCenter
                        spacing: 2
                        Repeater {
                            model: name.modelData.kind === "dots" ? 3 : 1
                            Rectangle { width: name.modelData.kind === "dots" ? 3 : 13; height: name.modelData.kind === "line" ? 2 : name.modelData.kind === "dots" ? 3 : 9; color: name.modelData.color }
                        }
                    }
                    Label { font.pixelSize: 11; opacity: 0.7; text: name.modelData.name }
                    Label {
                        width: graph.room(["–"].concat(root.hours.map(h => graph.told(name.modelData.key, h))))
                        horizontalAlignment: Text.AlignLeft
                        font.pixelSize: 11
                        text: graph.told(name.modelData.key, root.hour)
                    }
                }
            }
            Label {
                readonly property bool legend: true
                visible: graph.extras.length > 0
                width: graph.room(graph.extras)
                horizontalAlignment: Text.AlignLeft
                font.pixelSize: 11
                opacity: 0.7
                text: graph.extra
            }
        }
        Item {
            Layout.fillWidth: true
            implicitHeight: graph.tall
            Canvas {
                anchors.fill: parent
                readonly property var ready: visible && win.foreground && [root.hours, root.nights, root.imperial, graph.known, graph.span, width, theme.accent, theme.foreground, theme.light, look.style]
                onReadyChanged: if (ready) requestPaint()
                onPaint: {
                    const ctx = getContext("2d"), pixel = look.style === "pixel", foot = graph.base, perHour = root.x_(root.from + 3600000)
                    ctx.reset()
                    ctx.fillStyle = Qt.alpha("black", theme.light ? 0.035 : 0.13)
                    for (const night of root.nights) ctx.fillRect(root.x_(night.from), 0, root.x_(night.to) - root.x_(night.from), height)
                    for (const s of graph.known) {
                        // Unbroken runs of hours, so a gap in what is known stays one.
                        const runs = []
                        let before = 0
                        for (const h of root.hours) {
                            if (h[s.key] === undefined) continue
                            if (!runs.length || h.time - before > 7200000) runs.push([])
                            runs[runs.length - 1].push({ x: root.x_(h.time), y: graph.y_(graph.turn(h[s.key])) })
                            before = h.time
                        }
                        ctx.fillStyle = ctx.strokeStyle = s.color
                        for (const run of runs) {
                            if (s.kind === "bar") {
                                for (const p of run) if (foot - p.y > 0.3) {
                                    const high = Math.max(1, foot - p.y)
                                    ctx.fillRect(p.x, foot - high, Math.max(1, perHour - (perHour > 4 ? 1 : 0)), high)
                                }
                                continue
                            }
                            if (s.kind === "area") {
                                ctx.fillStyle = Qt.alpha(s.color, s.strength)
                                ctx.beginPath()
                                ctx.moveTo(run[0].x, foot)
                                for (const p of run) ctx.lineTo(p.x, p.y)
                                ctx.lineTo(run[run.length - 1].x, foot)
                                ctx.fill()
                                continue
                            }
                            const last = run[run.length - 1].x
                            if (!pixel && s.kind === "line") {
                                ctx.lineWidth = 2
                                ctx.lineJoin = "round"
                                ctx.beginPath()
                                run.forEach((p, i) => i ? ctx.lineTo(p.x, p.y) : ctx.moveTo(p.x, p.y))
                                ctx.stroke()
                                continue
                            }
                            // Squares of three, joined where a line is steep; every other one for dots.
                            const size = pixel ? 3 : 2, step = s.kind === "dots" ? size * 2 : size
                            let was = NaN
                            for (let i = 0, x = Math.ceil(run[0].x / step) * step; x <= last; x += step) {
                                while (i + 2 < run.length && run[i + 1].x < x) ++i
                                const a = run[i], b = run[i + 1] || a, raw = a.y + (b.x > a.x ? (b.y - a.y) * (x - a.x) / (b.x - a.x) : 0)
                                const y = pixel ? Math.round(raw / size) * size : raw
                                const over = s.kind === "dots" || isNaN(was) || Math.abs(y - was) <= size ? y : y > was ? was + size : y
                                const end = s.kind === "dots" || isNaN(was) || was <= y ? y : was - size
                                ctx.fillRect(x, over, size, Math.max(size, end - over + size))
                                was = y
                            }
                        }
                    }
                    if (!graph.arrows) return
                    // The way the wind blows, as often as there is room.
                    const every = [2, 3, 4, 6, 12].find(n => n * perHour >= 20) || 24
                    ctx.fillStyle = theme.foreground
                    for (const h of root.hours) {
                        if (h.wind === undefined || h.windFrom === undefined || h.time / 3600000 % every) continue
                        ctx.save()
                        ctx.translate(root.x_(h.time), graph.y_(graph.turn(h.wind)))
                        ctx.rotate((h.windFrom + 180) * Math.PI / 180)
                        ctx.beginPath()
                        ctx.moveTo(0, -6)
                        ctx.lineTo(4, 5)
                        ctx.lineTo(0, 2)
                        ctx.lineTo(-4, 5)
                        ctx.closePath()
                        ctx.fill()
                        ctx.restore()
                    }
                }
            }
            Repeater {
                model: graph.marks
                Label {
                    required property var modelData
                    // Within its own day, so that neighbors never meet.
                    x: Math.max(modelData.from + 3, Math.min(modelData.from + root.column - width - 3, modelData.x - width / 2))
                    y: Math.max(0, Math.min(graph.tall - height, modelData.under ? modelData.y + 2 : modelData.y - height - 1))
                    font.pixelSize: 11
                    opacity: modelData.main ? 1 : 0.65
                    style: Text.Outline
                    styleColor: theme.background
                    text: modelData.text
                }
            }
            Rectangle {
                visible: root.wall > root.from && root.wall < root.to
                x: root.x_(root.wall)
                width: 1
                height: parent.height
                color: theme.foreground
                opacity: 0.5
            }
            Rectangle {
                visible: root.pointed > 0
                x: root.x_(root.pointed)
                width: 1
                height: parent.height
                color: theme.accent
            }
        }
    }

    Item {
        objectName: "plot"
        visible: root.hours.length > 1
        Layout.fillWidth: true
        implicitHeight: graphs.implicitHeight

        ColumnLayout {
            id: graphs
            width: parent.width
            spacing: 14
            Graph {
                objectName: "graph.warmth"
                tall: 104
                turn: root.warm
                least: root.imperial ? 15 : 8
                unit: "%1°"
                sign: "°"
                series: [{ key: "dew", name: qsTr("Dew point"), color: root.blue, kind: "dots" },
                         { key: "feels", name: qsTr("Feels like"), color: root.faint, kind: "line", mark: "least" },
                         { key: "temperature", name: qsTr("Temperature"), color: theme.accent, kind: "line", mark: "most" }]
            }
            Graph {
                objectName: "graph.sky"
                scale: ({ low: 0, high: 100 })
                floor: 0
                unit: qsTr("%1%")
                sign: "%"
                series: [{ key: "cloud", name: qsTr("Cloud cover"), color: root.faint, kind: "area", strength: 0.13 },
                         { key: "chance", name: qsTr("Chance of rain"), color: root.blue, kind: "area", strength: 0.5, mark: "most" },
                         { key: "humidity", name: qsTr("Humidity"), color: theme.accent, kind: "line" }]
            }
            Graph {
                objectName: "graph.rain"
                tall: 64
                turn: root.water
                floor: 0
                least: root.imperial ? 0.1 : 2
                digits: root.imperial ? 2 : 1
                unit: root.imperial ? qsTr("%1 in") : qsTr("%1 mm")
                extra: isNaN(root.soFar) ? "" : qsTr("Since midnight: %1").arg(root.rain(root.soFar))
                extras: {
                    const list = []
                    let sum = NaN
                    for (const h of root.hours) {
                        if (h.time % 86400000 === 0) sum = 0
                        sum += h.rain === undefined ? NaN : h.rain
                        if (!isNaN(sum)) list.push(qsTr("Since midnight: %1").arg(root.rain(sum)))
                    }
                    return list
                }
                series: [{ key: "rain", name: qsTr("Rain or melted snow each hour"), color: root.blue, kind: "bar", mark: "most" }]
            }
            Graph {
                objectName: "graph.wind"
                turn: root.speed
                floor: 0
                least: 10
                arrows: true
                unit: root.imperial ? qsTr("%1 mph") : qsTr("%1 km/h")
                extras: root.hours.some(h => h.windFrom !== undefined) ? dayWeather.ways.map(way => qsTr("From the %1").arg(way)) : []
                extra: root.hour.windFrom === undefined ? "" : qsTr("From the %1").arg(dayWeather.ways[Math.round(root.hour.windFrom / 45) % 8])
                series: [{ key: "gusts", name: qsTr("Gusts"), color: root.faint, kind: "line", mark: "most" },
                         { key: "wind", name: qsTr("Wind"), color: theme.accent, kind: "line" }]
            }
            Graph {
                objectName: "graph.pressure"
                tall: 60
                turn: root.weight
                least: root.imperial ? 0.3 : 10
                digits: root.imperial ? 2 : 0
                unit: root.imperial ? qsTr("%1 inHg") : qsTr("%1 hPa")
                series: [{ key: "pressure", name: qsTr("Air pressure"), color: theme.accent, kind: "line", mark: "noon" }]
            }
        }
        HoverHandler {
            id: pointer
            // The nearest hour, unless it lies beyond what the source tells.
            readonly property real time: root.from + Math.round(point.position.x / root.width * (root.to - root.from) / 3600000) * 3600000
            readonly property real at: hovered && root.hours.some(h => h.time === time) ? time : 0
            onAtChanged: root.pointed = at
        }
        TapHandler {
            onTapped: event => {
                const which = Math.floor(event.position.x / root.column)
                if (which >= 0 && which < root.days.length) dayWeather.show(which)
            }
        }
    }
    Label {
        visible: root.hours.length > 1 && root.to - root.last > 86400000
        Layout.fillWidth: true
        horizontalAlignment: Text.AlignLeft
        wrapMode: Text.Wrap
        font.pixelSize: 12
        opacity: 0.65
        text: qsTr("%1 tells the hours only as far as the graphs go.").arg(weather.source)
    }
}
