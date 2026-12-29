import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "Garden.js" as Garden

// The weather this hour: the sky and the temperature, and the rest beside them.
GridLayout {
    id: root

    readonly property var hour: weather.hours.find(h => h.time === weather.townHour(win.minute)) || ({})
    readonly property var today: weather.days[0] || ({})
    // Only what the forecast has.
    readonly property var facts: {
        const list = [], add = (name, value, text) => { if (value !== undefined) list.push([name, text(value)]) }
        const percent = value => qsTr("%1%").arg(dayWeather.number(value))
        add(qsTr("Feels like"), hour.feels, dayWeather.degrees)
        add(qsTr("Dew point"), hour.dew, dayWeather.degrees)
        add(qsTr("Humidity"), hour.humidity, percent)
        add(qsTr("Cloud cover"), hour.cloud, percent)
        add(qsTr("Wind"), hour.wind, dayWeather.speed)
        add(qsTr("Wind from"), hour.windFrom, from => dayWeather.ways[Math.round(from / 45) % 8])
        add(qsTr("Gusts"), hour.gusts, dayWeather.speed)
        add(qsTr("UV index"), today.uv, value => dayWeather.number(value))
        return list
    }

    columns: width >= 960 ? 2 : 1
    columnSpacing: 36
    rowSpacing: 16

    RowLayout {
        visible: weather.now.temperature !== undefined
        Layout.fillWidth: false
        spacing: 14
        PixelIcon {
            visible: weather.now.code !== undefined
            picture: "weather_" + Garden.picture(weather.now.code, weather.now.light === false)
            Layout.preferredWidth: 56
            Layout.preferredHeight: 56
        }
        Title { wrapMode: Text.NoWrap; text: qsTr("Now") + "  " + dayWeather.degrees(weather.now.temperature) }
        Label { color: theme.accent; text: dayWeather.words(weather.now.code) }
    }
    GridLayout {
        Layout.fillWidth: true
        columns: root.width >= 960 ? root.facts.length : 4
        columnSpacing: 12
        rowSpacing: 12
        Repeater {
            model: root.facts
            ColumnLayout {
                id: fact
                required property var modelData
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                spacing: 2
                Label { Layout.fillWidth: true; font.pixelSize: 11; opacity: 0.7; text: fact.modelData[0] }
                Label { Layout.fillWidth: true; font.pixelSize: 13; text: fact.modelData[1] }
            }
        }
    }
}
