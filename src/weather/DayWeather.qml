import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts
import "Garden.js" as Garden

// One day of the forecast, closer up.
Popup {
    id: root

    property int index: 0
    readonly property var day: weather.days[index] || ({ date: 0, code: 3, high: 0, low: 0, rain: 0, chance: 0 })
    // Every second hour, for as many as fit side by side.
    readonly property var hours: visible ? weather.hours.filter(h => h.time >= day.date && h.time < day.date + 86400000 && h.time % 7200000 === 0) : []
    readonly property var ways: [qsTr("north"), qsTr("northeast"), qsTr("east"), qsTr("southeast"), qsTr("south"), qsTr("southwest"), qsTr("west"), qsTr("northwest")]

    function show(which) { index = which; open() }
    function step(by) { index = Math.max(0, Math.min(weather.days.length - 1, index + by)) }
    function number(value, digits) { return value.toLocaleString(Qt.locale(), "f", digits || 0) }
    function degrees(celsius) { return celsius === undefined ? "–" : number(Garden.degrees(celsius, weather.imperial)) + "°" }
    function time(ms) { return translator.language ? weather.clock(ms) : "" }
    function speed(kmh) { return weather.imperial ? qsTr("%1 mph").arg(number(kmh / 1.609344)) : qsTr("%1 km/h").arg(number(kmh)) }
    function words(code) {
        if (code === undefined) return ""
        if (code === 0) return qsTr("Clear")
        if (code === 1) return qsTr("Mostly clear")
        if (code === 2) return qsTr("Partly cloudy")
        if (code === 3) return qsTr("Overcast")
        if (code <= 48) return qsTr("Fog")
        if (code >= 95) return qsTr("Thunderstorms")
        if (code <= 55) return qsTr("Drizzle")
        if (code === 56 || code === 57 || code === 66 || code === 67) return qsTr("Freezing rain")
        if (code >= 71 && code <= 77 || code === 85 || code === 86) return qsTr("Snow")
        if (code >= 80) return qsTr("Showers")
        return code === 65 ? qsTr("Heavy rain") : qsTr("Rain")
    }
    // Only what the forecast has: far days can lack some of it.
    readonly property var facts: {
        const d = day, list = [], known = value => value != null
        if (known(d.feelsHigh) && known(d.feelsLow)) list.push([qsTr("Feels like"), qsTr("%1 to %2").arg(degrees(d.feelsLow)).arg(degrees(d.feelsHigh))])
        const rain = []
        if (known(d.rain)) rain.push(weather.imperial ? qsTr("%1 in").arg(number(d.rain / 25.4, 2)) : qsTr("%1 mm").arg(number(d.rain, 1)))
        if (known(d.chance)) rain.push(qsTr("%1%").arg(number(d.chance)))
        if (rain.length) list.push([qsTr("Rain"), rain.join(", ")])
        if (known(d.wind)) list.push([qsTr("Wind"), known(d.windFrom) ? qsTr("%1 from the %2").arg(speed(d.wind)).arg(ways[Math.round(d.windFrom / 45) % 8]) : speed(d.wind)])
        if (known(d.gusts)) list.push([qsTr("Gusts"), speed(d.gusts)])
        if (known(d.humidity)) list.push([qsTr("Humidity"), qsTr("%1%").arg(number(d.humidity))])
        if (known(d.uv)) list.push([qsTr("UV index"), number(d.uv)])
        if (known(d.sunrise)) list.push([qsTr("Sunrise"), time(d.sunrise)])
        if (known(d.sunset)) list.push([qsTr("Sunset"), time(d.sunset)])
        return list
    }

    parent: Overlay.overlay
    anchors.centerIn: parent
    Overlay.modal: Rectangle { color: Qt.alpha("black", 0.6) }
    width: Math.min(820, win.width / look.zoom - 60)
    scale: look.zoom
    enter: Transition {}
    exit: Transition {}
    modal: true
    focus: true
    padding: 28
    background: Panel { color: theme.background; edge: theme.accent; notch: 4; density: 0 }

    contentItem: ColumnLayout {
        LayoutMirroring.enabled: win.rightToLeft
        LayoutMirroring.childrenInherit: true
        spacing: 18
        // In here, since a popup keeps the window's own shortcuts out.
        Shortcut { sequence: "Left"; enabled: root.opened; onActivated: root.step(-1) }
        Shortcut { sequence: "Right"; enabled: root.opened; onActivated: root.step(1) }
        RowLayout {
            Layout.fillWidth: true
            spacing: 18
            PixelIcon { visible: root.day.code !== undefined; Layout.preferredWidth: 64; Layout.preferredHeight: 64; picture: "weather_" + Garden.picture(root.day.code) }
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 4
                Title { objectName: "dayName"; Layout.fillWidth: true; text: translator.language ? weather.dayName(root.day.date, "dddd d MMMM") : "" }
                Label { Layout.fillWidth: true; horizontalAlignment: Text.AlignLeft; color: theme.accent; text: root.words(root.day.code) }
            }
            Label { text: root.degrees(root.day.high); font.pixelSize: 28 }
            Label { text: root.degrees(root.day.low); font.pixelSize: 28; opacity: 0.55 }
        }
        HourStrip { objectName: "dayHours"; visible: root.hours.length > 1; Layout.fillWidth: true; hours: root.hours }
        GridLayout {
            Layout.fillWidth: true
            columns: root.width > 640 ? 4 : 2
            columnSpacing: 18
            rowSpacing: 14
            Repeater {
                model: root.facts
                ColumnLayout {
                    id: fact
                    required property var modelData
                    Layout.fillWidth: true
                    Layout.preferredWidth: 1
                    Layout.alignment: Qt.AlignTop
                    spacing: 2
                    Label { text: fact.modelData[0]; font.pixelSize: 12; opacity: 0.65 }
                    Label { Layout.fillWidth: true; horizontalAlignment: Text.AlignLeft; wrapMode: Text.Wrap; text: fact.modelData[1] }
                }
            }
        }
        RowLayout {
            Layout.fillWidth: true
            spacing: 6
            PixelButton { objectName: "dayBefore"; flat: true; enabled: root.index > 0; text: qsTr("Day before"); onClicked: root.step(-1) }
            PixelButton { objectName: "dayAfter"; flat: true; enabled: root.index < weather.days.length - 1; text: qsTr("Day after"); onClicked: root.step(1) }
            Item { Layout.fillWidth: true }
            PixelButton { text: qsTr("Close"); onClicked: root.close() }
        }
    }
}
