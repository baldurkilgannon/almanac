import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "Outdoors.js" as Outdoors

// The air pressure on a dial, as on the wall in a hallway, and where it is heading.
ColumnLayout {
    id: root

    Daylight { id: light; now: win.minute }
    readonly property real wall: light.wall
    readonly property var hours: weather.hours.filter(h => h.pressure !== undefined)
    readonly property real value: at(wall)
    readonly property bool known: !isNaN(value)
    readonly property real before: at(wall - 3 * 3600000)
    // Over the six hours round now, the same as Fishing tells.
    readonly property real change: Outdoors.pressure(weather.hours, Math.floor(wall / 3600000) * 3600000)
    readonly property string going: isNaN(change) ? "" : change < -1.5 ? "falling" : change > 1.5 ? "rising" : "steady"

    readonly property real lowest: 28 * 33.8639
    readonly property real highest: 31 * 33.8639

    // Between two hours it goes evenly; NaN outside what is known.
    function at(ms) {
        const next = hours.findIndex(h => h.time >= ms)
        if (next < 0) return NaN
        if (hours[next].time === ms) return hours[next].pressure
        if (next === 0 || hours[next].time - hours[next - 1].time > 7200000) return NaN
        const a = hours[next - 1], b = hours[next]
        return a.pressure + (b.pressure - a.pressure) * (ms - a.time) / (b.time - a.time)
    }
    function reading(hpa) {
        return weather.imperial ? qsTr("%1 inHg").arg((hpa / 33.8639).toLocaleString(Qt.locale(), "f", 2))
                                : qsTr("%1 hPa").arg(Math.round(hpa).toLocaleString(Qt.locale(), "f", 0).replace(/[^0-9\u0660-\u0669]/g, ""))
    }
    // Clockwise from the top, in radians.
    function angle(hpa) { return (Math.max(0, Math.min(1, (hpa - lowest) / (highest - lowest))) - 0.5) * 1.5 * Math.PI }

    readonly property string meaning: change < -6 ? qsTr("Falling fast. Wind and rain are likely soon.")
        : going === "falling" ? qsTr("Often a sign of cloud, wind or rain on the way.")
        : change > 6 ? qsTr("Rising fast. It often clears, but with gusty wind at first.")
        : going === "rising" ? qsTr("Drier and calmer weather usually follows.")
        : value > 1020 ? qsTr("High and steady. Settled weather tends to stay.")
        : value < 1005 ? qsTr("Low and steady. Unsettled weather tends to linger.") : qsTr("No big change in sight.")

    spacing: 12

    Title { text: qsTr("Barometer"); small: true }
    Label {
        visible: !root.known
        Layout.fillWidth: true
        wrapMode: Text.Wrap
        horizontalAlignment: Text.AlignLeft
        opacity: 0.75
        text: qsTr("This forecast came without the air pressure.")
    }
    RowLayout {
        visible: root.known
        Layout.fillWidth: true
        spacing: 28

        Item {
            id: dial
            objectName: "barometer"
            readonly property real value: root.value
            implicitWidth: 216
            implicitHeight: 216
            Accessible.role: Accessible.StaticText
            Accessible.name: root.known ? root.reading(root.value) : ""

            readonly property color face: theme.colors.lighter_background || theme.background
            readonly property color brass: theme.light ? "#9c7c48" : "#a08152"

            Canvas {
                id: canvas
                anchors.fill: parent
                readonly property var ready: visible && win.foreground && root.known
                    && [Math.round(root.value * 2), Math.round(root.before * 2), weather.imperial, theme.accent, theme.foreground, dial.face, look.style]
                onReadyChanged: if (ready) requestPaint()
                onPaint: {
                    const ctx = getContext("2d"), pixel = look.style === "pixel", c = width / 2, R = c - 2
                    ctx.reset()
                    // In pixels, everything is set out on a grid of twos.
                    const dot = (x, y, wide) => {
                        if (pixel) ctx.fillRect(Math.round((x - wide / 2) / 2) * 2, Math.round((y - wide / 2) / 2) * 2, wide, wide)
                        else { ctx.beginPath(); ctx.arc(x, y, wide / 2, 0, 7); ctx.fill() }
                    }
                    const line = (turn, from, to, wide, color) => {
                        const x = Math.sin(turn), y = -Math.cos(turn)
                        if (!pixel) {
                            ctx.strokeStyle = color; ctx.lineWidth = wide; ctx.lineCap = "round"
                            ctx.beginPath(); ctx.moveTo(c + x * from, c + y * from); ctx.lineTo(c + x * to, c + y * to); ctx.stroke()
                            return
                        }
                        ctx.fillStyle = color
                        for (let r = from; r <= to; r += 1) dot(c + x * r, c + y * r, wide)
                    }
                    // A brass ring with the light from the upper left, a shadow inside it, and the face.
                    const rings = [[R, 0], [R - 11, 1], [R - 14, 2]]
                    if (pixel) {
                        const tones = [1.35, 1.15, 1, 0.82, 0.66].map(k => k >= 1 ? Qt.lighter(dial.brass, k) : Qt.darker(dial.brass, 1 / k))
                        const shadow = Qt.darker(dial.face, 1.35)
                        for (let y = 1; y < height; y += 2) for (let x = 1; x < width; x += 2) {
                            const dx = x - c, dy = y - c, r = Math.sqrt(dx * dx + dy * dy)
                            if (r > R) continue
                            if (r > R - 11) {
                                // The ring is round: its inner half faces the other way.
                                const lit = -(dx + dy) / (r * 1.414) * (r > R - 6 ? 1 : -1)
                                ctx.fillStyle = tones[Math.max(0, Math.min(4, Math.round(2 - lit * 2 + ((x + y) / 2 % 2 ? 0.2 : -0.2))))]
                            } else ctx.fillStyle = r > R - 14 && dx + dy < 0 ? shadow : dial.face
                            ctx.fillRect(x - 1, y - 1, 2, 2)
                        }
                    } else rings.forEach(([r, k]) => {
                        ctx.fillStyle = k === 0 ? dial.brass : dial.face
                        ctx.beginPath(); ctx.arc(c, c, r, 0, 7); ctx.fill()
                    })
                    const unit = weather.imperial ? 3.38639 : 2, big = weather.imperial ? 5 : 10
                    for (let k = Math.ceil(root.lowest / unit - 0.01); k * unit <= root.highest + 0.01; ++k)
                        line(root.angle(k * unit), k % big ? R - 19 : R - 23, R - 17, 2, Qt.alpha(theme.foreground, k % big ? 0.45 : 0.9))
                    if (!isNaN(root.before)) line(root.angle(root.before), 0, R - 26, 2, dial.brass)
                    const to = root.angle(root.value)
                    line(to + Math.PI, 0, 18, 4, theme.accent)
                    line(to, 0, R - 22, pixel ? 4 : 3, theme.accent)
                    ctx.fillStyle = dial.brass
                    for (let r = 0; r <= 5; ++r) for (let t = 0; t < 12; ++t) dot(c + Math.cos(t * 0.524) * r, c + Math.sin(t * 0.524) * r, 2)
                }
            }
            component Mark: Label {
                property real hpa
                property real out
                x: dial.width / 2 + Math.sin(root.angle(hpa)) * out - width / 2
                y: dial.height / 2 - Math.cos(root.angle(hpa)) * out - height / 2
                font.pixelSize: 10
                // Still to be read with the hand across it.
                style: Text.Outline
                styleColor: dial.face
            }
            Repeater {
                model: weather.imperial ? [28, 29, 30, 31] : [960, 980, 1000, 1020, 1040]
                Mark {
                    required property var modelData
                    hpa: weather.imperial ? modelData * 33.8639 : modelData
                    out: 73
                    opacity: 0.8
                    text: String(modelData)
                }
            }
            Mark { hpa: 28.32 * 33.8639; out: 48; text: qsTr("Stormy") }
            Mark { hpa: 28.98 * 33.8639; out: 50; text: qsTr("Rain") }
            Mark { hpa: 29.5 * 33.8639; out: 52; text: qsTr("Change") }
            Mark { hpa: 30.02 * 33.8639; out: 50; text: qsTr("Fair") }
            Mark { hpa: 30.68 * 33.8639; out: 48; text: qsTr("Dry") }
            Label {
                objectName: "pressure"
                anchors.horizontalCenter: parent.horizontalCenter
                y: 160
                font.pixelSize: 13
                text: root.known ? root.reading(root.value) : ""
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 8
            Label {
                objectName: "pressureGoing"
                font.pixelSize: 20
                visible: text !== ""
                text: ({ falling: qsTr("Falling"), rising: qsTr("Rising"), steady: qsTr("Steady") })[root.going] || ""
            }
            Label {
                Layout.fillWidth: true
                wrapMode: Text.Wrap
                horizontalAlignment: Text.AlignLeft
                visible: root.going !== ""
                text: root.meaning
            }
            // From this morning to a day ahead.
            Item {
                id: chart
                Layout.fillWidth: true
                implicitHeight: 92
                readonly property real from: Math.max(root.hours.length ? root.hours[0].time : 0, root.wall - 12 * 3600000)
                readonly property real to: root.wall + 24 * 3600000
                readonly property var shown: root.hours.filter(h => h.time >= from && h.time <= to)
                readonly property real most: Math.max(...shown.map(h => h.pressure))
                readonly property real least: Math.min(...shown.map(h => h.pressure))
                function across(ms) { return (ms - from) / (to - from) * width }
                function down(hpa) { return 40 + 44 * ((most + least) / 2 - hpa) / Math.max(8, most - least) }
                Canvas {
                    anchors.fill: parent
                    readonly property var ready: visible && win.foreground && chart.shown.length > 1 && [chart.shown, width, Math.round(chart.across(root.wall)), theme.accent, theme.foreground, look.style]
                    onReadyChanged: if (ready) requestPaint()
                    onPaint: {
                        const ctx = getContext("2d"), pixel = look.style === "pixel"
                        ctx.reset()
                        if (chart.shown.length < 2) return
                        ctx.fillStyle = Qt.alpha(theme.foreground, 0.25)
                        ctx.fillRect(0, 74, width, 1)
                        ctx.fillStyle = Qt.alpha(theme.foreground, 0.6)
                        ctx.fillRect(Math.round(chart.across(root.wall)), 6, 1, 68)
                        ctx.fillStyle = ctx.strokeStyle = theme.accent
                        ctx.lineWidth = 2
                        const last = chart.across(chart.shown[chart.shown.length - 1].time)
                        for (let x = Math.max(0, chart.across(chart.shown[0].time)); x <= last; x += 3) {
                            const y = chart.down(root.at(chart.from + x / width * (chart.to - chart.from)))
                            if (isNaN(y)) continue
                            if (pixel) ctx.fillRect(Math.round(x / 3) * 3, Math.round(y / 3) * 3, 3, 3)
                            else ctx.lineTo(x, y)
                        }
                        if (!pixel) ctx.stroke()
                    }
                }
                Label { y: 77; font.pixelSize: 11; opacity: 0.65; visible: nowLabel.x > width + 8; text: light.clock(chart.from) }
                Label { id: nowLabel; y: 77; x: Math.max(0, Math.min(parent.width - width, chart.across(root.wall) - width / 2)); font.pixelSize: 11; text: qsTr("Now") }
                Label { y: 77; anchors.right: parent.right; font.pixelSize: 11; opacity: 0.65; text: light.clock(chart.to) }
            }
            Label {
                Layout.fillWidth: true
                wrapMode: Text.Wrap
                horizontalAlignment: Text.AlignLeft
                visible: !isNaN(root.before)
                font.pixelSize: 12
                opacity: 0.65
                text: qsTr("The thin brass hand shows where it stood three hours ago: %1.").arg(isNaN(root.before) ? "" : root.reading(root.before))
            }
        }
    }
}
