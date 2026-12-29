import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "Garden.js" as Garden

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
    readonly property int gutter: 46
    readonly property real wide: Math.max(1, width - gutter)
    readonly property real column: days.length ? wide / days.length : 0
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

    readonly property bool light: theme.light
    readonly property color red: light ? "#e34948" : "#e66767"
    readonly property color violet: light ? "#4a3aa7" : "#9085e9"
    readonly property color green: light ? "#1baf7a" : "#199e70"
    readonly property color blue: light ? "#257de0" : "#338ced"
    readonly property color amber: light ? "#b87900" : "#d28e05"

    function x_(ms) { return to > from ? (ms - from) / (to - from) * wide : 0 }
    function number(value, digits) { return value.toLocaleString(Qt.locale(), "f", digits || 0) }
    function warm(celsius) { return imperial ? celsius * 9 / 5 + 32 : celsius }
    function water(mm) { return imperial ? mm / 25.4 : mm }
    function speed(kmh) { return imperial ? kmh / 1.609344 : kmh }
    function weight(hpa) { return imperial ? hpa / 33.8639 : hpa }
    function same(value) { return value }
    function rain(mm) { return imperial ? qsTr("%1 in").arg(number(water(mm), 2)) : qsTr("%1 mm").arg(number(mm, 1)) }
    function day(ms, format) { return translator.language ? weather.dayName(ms, format) : "" }

    spacing: 14

    RowLayout {
        Layout.fillWidth: true
        Layout.leftMargin: root.gutter
        spacing: 0
        Repeater {
            model: root.days
            Panel {
                id: cell
                required property var modelData
                required property int index
                objectName: "day." + index
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                Layout.fillHeight: true
                implicitHeight: facts.implicitHeight + 16
                color: over.hovered ? theme.colors.selection : theme.background
                edge: over.hovered ? theme.accent : Qt.alpha(theme.foreground, 0.2)
                Accessible.role: Accessible.Button
                Accessible.name: root.day(modelData.date, "dddd")
                Accessible.onPressAction: dayWeather.show(index)
                HoverHandler { id: over; cursorShape: Qt.PointingHandCursor }
                TapHandler { onTapped: dayWeather.show(cell.index) }
                ColumnLayout {
                    id: facts
                    y: 8
                    width: parent.width
                    spacing: 4
                    component Line: Label {
                        Layout.fillWidth: true
                        horizontalAlignment: Text.AlignHCenter
                        font.pixelSize: 12
                    }
                    Line { text: root.day(cell.modelData.date, "ddd"); opacity: 0.7 }
                    Line { text: root.day(cell.modelData.date, "d"); opacity: 0.7 }
                    PixelIcon { opacity: cell.modelData.code === undefined ? 0 : 1; Layout.alignment: Qt.AlignHCenter; Layout.preferredWidth: 36; Layout.preferredHeight: 36; picture: "weather_" + Garden.picture(cell.modelData.code) }
                    // Only where the longest of them fits.
                    Line { visible: root.column >= 108; wrapMode: Text.Wrap; Layout.preferredHeight: 32; text: dayWeather.words(cell.modelData.code) }
                    Line { font.pixelSize: 14; text: cell.modelData.high === undefined ? "–" : root.number(Garden.degrees(cell.modelData.high, root.imperial)) + "°" }
                    Line {
                        readonly property bool frost: cell.modelData.low <= 0
                        font.pixelSize: 14
                        text: cell.modelData.low === undefined ? "–" : root.number(Garden.degrees(cell.modelData.low, root.imperial)) + "°"
                        color: frost ? "#5f9fd0" : theme.foreground
                        opacity: frost ? 1 : 0.6
                    }
                    // Kept in place on dry days, so the columns line up.
                    Line { text: !(cell.modelData.rain > 0) ? "" : root.column < 64 ? root.number(root.water(cell.modelData.rain), root.imperial ? 2 : 1) : root.rain(cell.modelData.rain); font.pixelSize: 11; color: "#5f9fd0"; Layout.preferredHeight: 14 }
                }
            }
        }
    }

    // Which hour the numbers are of.
    Label {
        objectName: "graphHour"
        visible: root.hours.length > 1
        Layout.fillWidth: true
        Layout.leftMargin: root.gutter
        horizontalAlignment: Text.AlignLeft
        color: theme.accent
        text: root.hour.time ? [root.day(root.hour.time, "dddd d MMMM"), root.pointed || root.hour.time !== root.thisHour ? weather.clock(root.hour.time) : qsTr("Now"), dayWeather.words(root.hour.code)].filter(s => !!s).join("  ·  ") : ""
    }

    // Some measures of one kind on one scale. Each of `series` is
    // { key, name, color, kind: "line", "area" or "bar" }.
    component Graph: ColumnLayout {
        id: graph

        property var series: []
        property int tall: 96
        property int digits: 0
        property string unit: ""
        property var turn: root.same
        // The scale at least covers these, and never goes under `floor`.
        property real floor: -Infinity
        property real least: 0
        property var scale: null
        property bool arrows: false
        property string extra: ""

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
            // Round steps, as many as the height has room for.
            const rough = (high - low) / (graph.tall / 24), power = Math.pow(10, Math.floor(Math.log10(rough)))
            const step = [1, 2, 5, 10].map(n => n * power).find(n => n >= rough * 0.999)
            return { low: Math.floor(low / step + 1e-6) * step, high: Math.ceil(high / step - 1e-6) * step, step: step }
        }
        readonly property var ticks: {
            const list = []
            for (let i = 0; known.length && i <= Math.round((span.high - span.low) / span.step) && i < 12; ++i) list.push(span.low + i * span.step)
            return list
        }
        function y_(value) { return 4 + (tall - 8) * (1 - (value - span.low) / (span.high - span.low)) }

        visible: known.length > 0
        Layout.fillWidth: true
        spacing: 6

        Flow {
            Layout.fillWidth: true
            Layout.leftMargin: root.gutter
            spacing: 18
            Repeater {
                model: graph.known
                Row {
                    id: name
                    required property var modelData
                    readonly property var value: root.hour[modelData.key]
                    spacing: 7
                    Rectangle { anchors.verticalCenter: parent.verticalCenter; width: 12; height: name.modelData.kind === "line" ? 3 : 10; color: name.modelData.color }
                    Label { font.pixelSize: 12; opacity: 0.75; text: name.modelData.name }
                    Label { font.pixelSize: 12; text: name.value === undefined ? "–" : graph.unit.arg(root.number(graph.turn(name.value), graph.digits)) }
                }
            }
            Label { visible: text !== ""; font.pixelSize: 12; opacity: 0.75; text: graph.extra }
        }
        Item {
            id: field
            Layout.fillWidth: true
            implicitHeight: graph.tall
            Repeater {
                model: graph.ticks
                Label {
                    required property real modelData
                    width: root.gutter - 8
                    y: Math.max(-2, Math.min(graph.tall - height + 2, graph.y_(modelData) - height / 2))
                    horizontalAlignment: Text.AlignRight
                    font.pixelSize: 11
                    opacity: 0.7
                    text: root.number(modelData, Math.max(0, -Math.floor(Math.log10(graph.span.step) + 1e-6)))
                }
            }
            Canvas {
                id: plot
                x: root.gutter
                width: root.wide
                height: graph.tall
                readonly property var ready: visible && win.foreground && [root.hours, root.nights, root.imperial, graph.known, graph.span, width, theme.foreground, theme.light, look.style]
                onReadyChanged: if (ready) requestPaint()
                onPaint: {
                    const ctx = getContext("2d"), pixel = look.style === "pixel", foot = graph.y_(graph.span.low), perHour = root.x_(root.from + 3600000)
                    ctx.reset()
                    ctx.fillStyle = Qt.alpha("black", theme.light ? 0.06 : 0.2)
                    for (const night of root.nights) ctx.fillRect(root.x_(night.from), 0, root.x_(night.to) - root.x_(night.from), height)
                    ctx.fillStyle = Qt.alpha(theme.foreground, 0.12)
                    for (const tick of graph.ticks) ctx.fillRect(0, Math.round(graph.y_(tick)), width, 1)
                    for (const day of root.days) ctx.fillRect(Math.round(root.x_(day.date)), 0, 1, height)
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
                                ctx.fillStyle = s.color
                            }
                            if (!pixel) {
                                ctx.lineWidth = s.kind === "area" ? 1 : 2
                                ctx.lineJoin = "round"
                                ctx.beginPath()
                                run.forEach((p, i) => i ? ctx.lineTo(p.x, p.y) : ctx.moveTo(p.x, p.y))
                                ctx.stroke()
                                continue
                            }
                            // Squares of two, joined where the line is steep.
                            const size = 2
                            let was = NaN
                            for (let i = 0, x = Math.ceil(run[0].x / size) * size; x <= run[run.length - 1].x; x += size) {
                                while (i + 2 < run.length && run[i + 1].x < x) ++i
                                const a = run[i], b = run[i + 1] || a, y = Math.round((a.y + (b.x > a.x ? (b.y - a.y) * (x - a.x) / (b.x - a.x) : 0)) / size) * size
                                const top = isNaN(was) ? y : was < y ? was + size : Math.min(y, was), low = isNaN(was) || was <= y ? y : was - size
                                ctx.fillRect(x, Math.min(top, y), size, Math.max(size, low - Math.min(top, y) + size))
                                was = y
                            }
                        }
                    }
                    if (!graph.arrows) return
                    // The way the wind blows, as often as there is room.
                    const every = [2, 3, 4, 6, 12].find(n => n * perHour >= 15) || 24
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
            Rectangle {
                visible: root.wall > root.from && root.wall < root.to
                x: root.gutter + root.x_(root.wall)
                width: 1
                height: parent.height
                color: theme.foreground
                opacity: 0.6
            }
            Rectangle {
                visible: root.pointed > 0
                x: root.gutter + root.x_(root.pointed)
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
                tall: 120
                turn: root.warm
                least: root.imperial ? 15 : 8
                unit: "%1°"
                series: [{ key: "dew", name: qsTr("Dew point"), color: root.green, kind: "line" },
                         { key: "feels", name: qsTr("Feels like"), color: root.violet, kind: "line" },
                         { key: "temperature", name: qsTr("Temperature"), color: root.red, kind: "line" }]
            }
            Graph {
                objectName: "graph.sky"
                tall: 110
                scale: ({ low: 0, high: 100, step: 25 })
                unit: qsTr("%1%")
                series: [{ key: "cloud", name: qsTr("Cloud cover"), color: root.light ? "#8a8a8a" : "#a0a0a0", kind: "area", strength: 0.22 },
                         { key: "chance", name: qsTr("Chance of rain"), color: root.blue, kind: "area", strength: 0.38 },
                         { key: "humidity", name: qsTr("Humidity"), color: root.amber, kind: "line" }]
            }
            Graph {
                objectName: "graph.rain"
                tall: 80
                turn: root.water
                floor: 0
                least: root.imperial ? 0.1 : 2
                digits: root.imperial ? 2 : 1
                unit: root.imperial ? qsTr("%1 in") : qsTr("%1 mm")
                extra: isNaN(root.soFar) ? "" : qsTr("Since midnight: %1").arg(root.rain(root.soFar))
                series: [{ key: "rain", name: qsTr("Rain or melted snow each hour"), color: root.blue, kind: "bar" }]
            }
            Graph {
                objectName: "graph.wind"
                tall: 96
                turn: root.speed
                floor: 0
                least: 10
                arrows: true
                unit: root.imperial ? qsTr("%1 mph") : qsTr("%1 km/h")
                extra: root.hour.windFrom === undefined ? "" : qsTr("From the %1").arg(dayWeather.ways[Math.round(root.hour.windFrom / 45) % 8])
                series: [{ key: "gusts", name: qsTr("Gusts"), color: root.light ? "#8a8a8a" : "#a0a0a0", kind: "line" },
                         { key: "wind", name: qsTr("Wind"), color: root.blue, kind: "line" }]
            }
            Graph {
                objectName: "graph.pressure"
                tall: 80
                turn: root.weight
                least: root.imperial ? 0.3 : 10
                digits: root.imperial ? 2 : 0
                unit: root.imperial ? qsTr("%1 inHg") : qsTr("%1 hPa")
                series: [{ key: "pressure", name: qsTr("Air pressure"), color: root.violet, kind: "line" }]
            }
        }
        HoverHandler {
            id: pointer
            // The nearest hour, unless it lies beyond what the source tells.
            readonly property real time: root.from + Math.round((point.position.x - root.gutter) / root.wide * (root.to - root.from) / 3600000) * 3600000
            readonly property real at: hovered && point.position.x >= root.gutter && root.hours.some(h => h.time === time) ? time : 0
            onAtChanged: root.pointed = at
        }
        TapHandler {
            onTapped: event => {
                const which = Math.floor((event.position.x - root.gutter) / root.column)
                if (which >= 0 && which < root.days.length) dayWeather.show(which)
            }
        }
    }
    Label {
        visible: root.hours.length > 1 && root.to - root.last > 86400000
        Layout.fillWidth: true
        Layout.leftMargin: root.gutter
        horizontalAlignment: Text.AlignLeft
        wrapMode: Text.Wrap
        font.pixelSize: 12
        opacity: 0.65
        text: qsTr("%1 tells the hours only as far as the graphs go.").arg(weather.source)
    }
}
