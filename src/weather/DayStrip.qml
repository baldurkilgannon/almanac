import QtQuick
import QtQuick.Controls
import "Garden.js" as Garden

// Some days side by side, drawn as HourStrip draws hours: the day, the sky, the
// highs and lows as two lines, and the rain. A click shows the day closer up.
Item {
    id: root

    property var days: []
    // Larger, to be read across a room.
    property bool tv: false
    readonly property real column: days.length ? width / days.length : 0
    readonly property var warmth: days.reduce((list, d) => list.concat([d.high, d.low]), []).filter(t => t !== undefined)
    readonly property real warmest: Math.max(...warmth)
    readonly property real coldest: Math.min(...warmth)
    // The sky in words only where the longest of them fits.
    readonly property bool wordy: !tv && column >= 100
    readonly property int crest: wordy ? 100 : 82
    readonly property int foot: crest + 78

    function depth(warm) { return crest + 44 * (0.5 + ((warmest + coldest) / 2 - warm) / Math.max(8, warmest - coldest)) }
    function number(value, digits) { return value.toLocaleString(Qt.locale(), "f", digits || 0) }
    function degrees(celsius) { return celsius === undefined ? "" : number(Garden.degrees(celsius, weather.imperial)) + "°" }
    // Without its unit where that would not fit.
    function rain(mm) {
        if (!(mm > 0)) return ""
        const amount = weather.imperial ? number(mm / 25.4, 2) : number(mm, 1)
        return column < 64 ? amount : weather.imperial ? qsTr("%1 in").arg(amount) : qsTr("%1 mm").arg(amount)
    }

    implicitHeight: foot + (tv ? 39 : 34)

    Canvas {
        anchors.fill: parent
        readonly property var ready: visible && win.foreground && [root.days, width, root.crest, theme.accent, theme.foreground, look.style]
        onReadyChanged: if (ready) requestPaint()
        onPaint: {
            const ctx = getContext("2d"), pixel = look.style === "pixel"
            ctx.reset()
            for (const key of ["low", "high"]) {
                const color = key === "high" ? theme.accent : Qt.alpha(theme.foreground, 0.35)
                ctx.fillStyle = ctx.strokeStyle = color
                ctx.lineWidth = 2
                ctx.lineJoin = "round"
                for (let i = 0; i + 1 < root.days.length; ++i) {
                    const a = root.days[i][key], b = root.days[i + 1][key], from = (i + 0.5) * root.column
                    if (a === undefined || b === undefined) continue
                    if (!pixel) {
                        ctx.beginPath()
                        ctx.moveTo(from, root.depth(a))
                        ctx.lineTo(from + root.column, root.depth(b))
                        ctx.stroke()
                        continue
                    }
                    for (let x = Math.ceil(from / 3) * 3; x < from + root.column; x += 3) {
                        const k = (x - from) / root.column
                        ctx.fillRect(x, Math.round(root.depth(a + (b - a) * k * k * (3 - 2 * k)) / 3) * 3, 3, 3)
                    }
                }
            }
        }
    }
    Repeater {
        model: root.days
        Item {
            id: day
            required property var modelData
            required property int index
            objectName: "day." + index
            x: index * root.column
            width: root.column
            height: root.height
            Accessible.role: Accessible.Button
            Accessible.name: translator.language ? weather.dayName(modelData.date, "dddd") : ""
            Accessible.onPressAction: dayWeather.show(index)
            HoverHandler { id: over; cursorShape: Qt.PointingHandCursor }
            TapHandler { onTapped: dayWeather.show(day.index) }
            component Line: Label {
                width: day.width
                horizontalAlignment: Text.AlignHCenter
                font.pixelSize: root.tv ? 14 : 11
            }
            Rectangle {
                anchors.fill: parent
                anchors.margins: -2
                visible: over.hovered
                color: Qt.alpha(theme.accent, 0.1)
                radius: look.style === "soft" ? 8 : 0
            }
            Line {
                opacity: day.index === 0 ? 1 : 0.7
                color: day.index === 0 ? theme.accent : theme.foreground
                text: translator.language ? weather.dayName(day.modelData.date, "ddd d") : ""
            }
            PixelIcon { visible: day.modelData.code !== undefined; anchors.horizontalCenter: parent.horizontalCenter; y: 20; width: 36; height: 36; picture: "weather_" + Garden.picture(day.modelData.code) }
            Line { visible: root.wordy; y: 60; opacity: 0.7; text: dayWeather.words(day.modelData.code) }
            Line {
                visible: day.modelData.high !== undefined
                y: visible ? root.depth(day.modelData.high) - (root.tv ? 27 : 22) : 0
                font.pixelSize: root.tv ? 17 : 13
                text: root.degrees(day.modelData.high)
            }
            Line {
                visible: day.modelData.low !== undefined
                readonly property bool frost: day.modelData.low <= 0
                y: visible ? root.depth(day.modelData.low) + 6 : 0
                font.pixelSize: root.tv ? 17 : 13
                color: frost ? "#5f9fd0" : theme.foreground
                opacity: frost ? 1 : 0.65
                text: root.degrees(day.modelData.low)
            }
            Line { y: root.foot; visible: day.modelData.chance >= 10; color: "#5f9fd0"; text: visible ? qsTr("%1%").arg(root.number(day.modelData.chance)) : "" }
            Line { y: root.foot + (root.tv ? 18 : 16); color: "#5f9fd0"; text: root.rain(day.modelData.rain) }
        }
    }
}
