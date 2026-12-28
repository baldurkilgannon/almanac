import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "Garden.js" as Garden

// The week's weather in a row, and a line when frost is on the way.
ColumnLayout {
    id: root

    readonly property var frost: weather.days.find(d => d.low <= 0)
    readonly property bool imperial: weather.imperial

    function degrees(celsius) { return Garden.degrees(celsius, imperial).toLocaleString(Qt.locale(), "f", 0) + "°" }
    function rain(mm) {
        return imperial ? qsTr("%1 in").arg((mm / 25.4).toLocaleString(Qt.locale(), "f", 1)) : qsTr("%1 mm").arg(Math.round(mm).toLocaleString(Qt.locale(), "f", 0))
    }
    function day(ms, format) { return translator.language ? new Date(ms).toLocaleString(Qt.locale(), format) : "" }

    spacing: 12

    RowLayout {
        spacing: 4
        Repeater {
            model: weather.days
            ColumnLayout {
                id: cell
                required property var modelData
                Layout.preferredWidth: 84
                Layout.maximumWidth: 84
                spacing: 6
                Label { Layout.alignment: Qt.AlignHCenter; text: root.day(cell.modelData.date, "ddd"); opacity: 0.7 }
                WeatherIcon { Layout.alignment: Qt.AlignHCenter; Layout.preferredWidth: 36; Layout.preferredHeight: 36; picture: Garden.picture(cell.modelData.code) }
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
    Label {
        objectName: "frost"
        visible: !!root.frost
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
        text: qsTr("Rain: last week %1, coming week %2").arg(root.rain(weather.rainBefore)).arg(root.rain(weather.days.reduce((sum, d) => sum + d.rain, 0)))
    }
}
