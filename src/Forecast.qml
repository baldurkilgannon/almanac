import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "Garden.js" as Garden

// The next hours, the week's days to click on (in full, with graphs), and a line when frost is on the way.
ColumnLayout {
    id: root

    property bool full: false
    readonly property var frost: weather.days.find(d => d.low <= 0)
    readonly property bool imperial: weather.imperial

    // Twelve hours from the one the town's clock is in.
    property real now: Date.now()
    readonly property real hour: weather.updated ? weather.townHour(now) : 0
    readonly property var next: weather.hours.filter(h => h.time >= hour).slice(0, 12)
    Timer {
        interval: 60000
        repeat: true
        running: root.visible && win.foreground
        triggeredOnStart: true
        onTriggered: root.now = Date.now()
    }

    function degrees(celsius) { return celsius === undefined ? "–" : Garden.degrees(celsius, imperial).toLocaleString(Qt.locale(), "f", 0) + "°" }
    function rain(mm) {
        if (!isFinite(mm)) return "–"
        return imperial ? qsTr("%1 in").arg((mm / 25.4).toLocaleString(Qt.locale(), "f", 1)) : qsTr("%1 mm").arg(Math.round(mm).toLocaleString(Qt.locale(), "f", 0))
    }
    function day(ms, format) { return translator.language ? weather.dayName(ms, format) : "" }

    spacing: 12

    RowLayout {
        visible: root.full && weather.now.temperature !== undefined
        spacing: 14
        PixelIcon {
            visible: weather.now.code !== undefined
            picture: "weather_" + Garden.picture(weather.now.code, weather.now.light === false)
            Layout.preferredWidth: 56
            Layout.preferredHeight: 56
        }
        Title { text: qsTr("Now") + "  " + root.degrees(weather.now.temperature) }
        Label {
            color: theme.accent
            text: dayWeather.words(weather.now.code)
        }
        Item { Layout.fillWidth: true }
        Label {
            opacity: 0.7
            text: weather.source
        }
    }
    Title { visible: root.next.length > 1; text: qsTr("Next 12 hours"); small: true }
    HourStrip {
        objectName: "nextHours"
        visible: root.next.length > 1
        Layout.fillWidth: true
        Layout.maximumWidth: 820
        hours: root.next
        fromNow: root.next.length > 0 && root.next[0].time === root.hour
    }
    Title { text: root.full ? qsTr("The days ahead, hour by hour") : qsTr("The week"); small: true }
    Loader {
        active: root.full
        visible: active
        Layout.fillWidth: true
        source: "qrc:/Graphs.qml"
    }
    RowLayout {
        visible: !root.full
        spacing: 6
        Repeater {
            model: root.full ? [] : weather.days.slice(0, 7)
            Panel {
                id: cell
                required property var modelData
                required property int index
                objectName: "day." + index
                Layout.preferredWidth: 84
                Layout.fillWidth: true
                Layout.maximumWidth: 112
                implicitHeight: facts.implicitHeight + 20
                color: over.hovered ? theme.colors.selection : theme.background
                edge: over.hovered ? theme.accent : Qt.alpha(theme.foreground, 0.2)
                Accessible.role: Accessible.Button
                Accessible.name: root.day(modelData.date, "dddd")
                HoverHandler { id: over; cursorShape: Qt.PointingHandCursor }
                TapHandler { onTapped: dayWeather.show(cell.index) }
                ColumnLayout {
                    id: facts
                    anchors.centerIn: parent
                    spacing: 6
                    Label { Layout.alignment: Qt.AlignHCenter; text: root.day(cell.modelData.date, "ddd"); opacity: 0.7 }
                    PixelIcon { opacity: cell.modelData.code === undefined ? 0 : 1; Layout.alignment: Qt.AlignHCenter; Layout.preferredWidth: 36; Layout.preferredHeight: 36; picture: "weather_" + Garden.picture(cell.modelData.code) }
                    Label { Layout.alignment: Qt.AlignHCenter; text: root.degrees(cell.modelData.high) }
                    Label {
                        Layout.alignment: Qt.AlignHCenter
                        text: root.degrees(cell.modelData.low)
                        color: cell.modelData.low <= 0 ? "#5f9fd0" : theme.foreground
                        opacity: cell.modelData.low <= 0 ? 1 : 0.6
                    }
                    // Kept in place on dry days, so the columns line up.
                    Label {
                        Layout.alignment: Qt.AlignHCenter
                        text: qsTr("%1%").arg(Math.round(cell.modelData.chance).toLocaleString(Qt.locale(), "f", 0))
                        font.pixelSize: 12
                        color: "#5f9fd0"
                        opacity: cell.modelData.chance >= 20 ? 1 : 0
                    }
                }
            }
        }
    }
    Label {
        objectName: "frost"
        visible: root.full && !!root.frost
        Layout.fillWidth: true
        horizontalAlignment: Text.AlignLeft
        wrapMode: Text.Wrap
        color: "#5f9fd0"
        text: root.frost ? qsTr("Frost on %1: down to %2. Cover anything tender.").arg(root.day(root.frost.date, "dddd")).arg(root.degrees(root.frost.low)) : ""
    }
    Label {
        Layout.fillWidth: true
        horizontalAlignment: Text.AlignLeft
        wrapMode: Text.Wrap
        opacity: 0.75
        visible: root.full && (isFinite(weather.rainBefore) || weather.days.length >= 7 && weather.days.slice(0, 7).every(d => d.rain !== undefined))
        text: qsTr("Rain: last week %1, coming week %2").arg(root.rain(weather.rainBefore)).arg(root.rain(weather.days.length < 7 ? NaN : weather.days.slice(0, 7).reduce((sum, d) => sum + d.rain, 0)))
    }
}
