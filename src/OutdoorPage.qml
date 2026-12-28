import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts
import "Moon.js" as Moon
import "Outdoors.js" as Outdoors

// Fishing or Hunting: the day's light, the weather that matters and the moon's feeding times.
Flickable {
    id: root

    required property bool fishing
    readonly property bool typing: seasons.typing || (!!water.item && water.item.typing)
    readonly property bool placed: !!weather.place.name
    readonly property var here: weather.hours.filter(h => h.time >= Math.floor(light.wall / 3600000) * 3600000)
    readonly property var hour: here[0] || ({})
    readonly property real change: Outdoors.pressure(weather.hours, Math.floor(light.wall / 3600000) * 3600000)
    readonly property var next: light.sun.feeding.concat(light.usual ? tomorrow.sun.feeding : []).filter(f => f.to > light.wall)[0]
    // Shooting light, by the usual rule.
    readonly property real late: outdoors.late ? 1800000 : 0

    function legal(sun) { return light.span(sun.rise - 1800000, sun.set + late) }
    function number(value) { return Math.round(value).toLocaleString(Qt.locale(), "f", 0) }

    contentHeight: column.implicitHeight + 56
    boundsBehavior: Flickable.StopAtBounds
    ScrollBar.vertical: ScrollBar {}

    Daylight { id: light; now: win.minute }
    Daylight { id: tomorrow; now: win.minute; ahead: 1 }

    component Text_: Label {
        Layout.fillWidth: true
        horizontalAlignment: Text.AlignLeft
        wrapMode: Text.Wrap
    }
    component Fact: ColumnLayout {
        property string name
        property string value
        visible: value !== ""
        Layout.fillWidth: true
        Layout.preferredWidth: 1
        Layout.alignment: Qt.AlignTop
        spacing: 2
        Label { text: name; font.pixelSize: 12; opacity: 0.65 }
        Text_ { text: value }
    }
    component Rating: Row {
        property int value
        spacing: 3
        Accessible.name: qsTr("%1 of 4").arg(value)
        Repeater {
            model: 4
            Rectangle {
                required property int index
                width: 9
                height: 9
                radius: look.style === "pixel" ? 0 : 5
                color: index < parent.value ? theme.accent : Qt.alpha(theme.foreground, 0.2)
            }
        }
    }

    ColumnLayout {
        id: column
        x: 28
        y: 28
        width: root.width - 56
        spacing: 22

        RowLayout {
            Layout.fillWidth: true
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 6
                Title { Layout.fillWidth: true; text: root.fishing ? qsTr("Fishing") : qsTr("Hunting") }
                Text_ { visible: root.placed; textFormat: Text.PlainText; opacity: 0.75; text: root.placed ? [weather.place.name, weather.place.region].filter(s => !!s).join(", ") : "" }
            }
            PixelButton { text: root.placed ? qsTr("Weather") : qsTr("Pick a town"); onClicked: win.go("weather") }
        }

        ColumnLayout {
            visible: root.placed && light.usual
            Layout.fillWidth: true
            spacing: 14
            Title { text: root.fishing ? qsTr("Today on the water") : qsTr("Today in the field"); small: true }
            Text_ {
                objectName: "legalLight"
                visible: !root.fishing
                font.pixelSize: 18
                text: qsTr("Shooting light: %1").arg(root.legal(light.sun))
            }
            PixelSwitch {
                objectName: "late"
                visible: !root.fishing
                text: qsTr("Ends half an hour after sunset, not at sunset")
                checked: outdoors.late
                onToggled: outdoors.late = checked
            }
            Text_ {
                visible: !root.fishing
                opacity: 0.65
                font.pixelSize: 12
                text: qsTr("Worked out for the town, starting half an hour before sunrise. Many places use this, but the end differs, and US seasons for migratory birds mostly stop at sunset. Your own rules decide.")
            }
            DayChart {
                Layout.fillWidth: true
                Layout.maximumWidth: 980
                from: light.midnight
                to: light.midnight + 86400000
                now: light.wall
                rise: light.sun.rise
                set: light.sun.set
                hours: weather.hours
                bands: root.fishing ? [
                    { from: light.sun.dawn || light.sun.rise, to: light.sun.rise + 3600000, color: "#c9a13f", label: qsTr("Dawn") },
                    { from: light.sun.set - 3600000, to: light.sun.dusk || light.sun.set, color: "#c9a13f", label: qsTr("Dusk") }
                ] : [{ from: light.sun.rise - 1800000, to: light.sun.set + root.late, color: "#c9a13f", label: qsTr("Shooting light") }]
                jobs: light.sun.feeding.map(f => ({ from: f.from, to: f.to, label: f.major ? qsTr("Major") : qsTr("Minor") }))
            }
            GridLayout {
                Layout.fillWidth: true
                columns: root.width > 640 ? 4 : 2
                columnSpacing: 18
                rowSpacing: 14
                Fact { name: qsTr("Sunrise"); value: light.clock(light.sun.rise) }
                Fact { name: qsTr("Sunset"); value: light.clock(light.sun.set) }
                Fact { name: qsTr("Moon"); value: glossary.entry(Moon.nameKey(win.minute).slice(6)).name + ", " + qsTr("%1%").arg(root.number(Moon.illumination(win.minute) * 100)) }
                Fact { name: qsTr("Next feeding time"); value: root.next ? light.span(root.next.from, root.next.to) : "" }
                Fact {
                    name: qsTr("Wind")
                    value: root.hour.wind === undefined ? "" : root.hour.windFrom === undefined ? dayWeather.speed(root.hour.wind)
                        : qsTr("%1 from the %2").arg(dayWeather.speed(root.hour.wind)).arg(dayWeather.ways[Math.round(root.hour.windFrom / 45) % 8])
                }
                Fact { name: qsTr("Sky"); value: dayWeather.words(root.hour.code) }
                Fact {
                    name: qsTr("Air pressure")
                    value: isNaN(root.change) ? "" : root.change > 1.5 ? qsTr("Rising") : root.change < -1.5 ? qsTr("Falling") : qsTr("Steady")
                }
            }
            Text_ {
                visible: root.fishing && !isNaN(root.change)
                opacity: 0.75
                text: root.change < -1.5 ? qsTr("Many anglers find fish feed well while the pressure falls ahead of a front.")
                    : root.change > 1.5 ? qsTr("After a front, with the pressure rising, fish are often slow. Try deeper and slower.") : qsTr("Steady pressure: light and food matter more today.")
            }
        }
        Text_ { visible: !root.placed; text: qsTr("Pick a town under Weather to see its light, wind and moon times.") }

        // Which way scent and arrows go.
        ColumnLayout {
            visible: !root.fishing && winds.model.length > 1
            Layout.fillWidth: true
            spacing: 8
            Title { text: qsTr("Wind in the next hours"); small: true }
            RowLayout {
                Layout.fillWidth: true
                Layout.maximumWidth: 820
                Repeater {
                    id: winds
                    model: root.here.filter(h => h.wind !== undefined && h.windFrom !== undefined).slice(0, 12)
                    ColumnLayout {
                        id: gust
                        required property var modelData
                        Layout.fillWidth: true
                        Layout.preferredWidth: 1
                        Label { Layout.alignment: Qt.AlignHCenter; font.pixelSize: 11; opacity: 0.7; text: light.clock(gust.modelData.time).replace(/[:.]00/, "") }
                        Label { Layout.alignment: Qt.AlignHCenter; font.pixelSize: 20; color: theme.accent; text: "↑"; rotation: gust.modelData.windFrom + 180 }
                        Label { Layout.alignment: Qt.AlignHCenter; font.pixelSize: 12; text: root.number(weather.imperial ? gust.modelData.wind / 1.609344 : gust.modelData.wind) }
                    }
                }
            }
            Text_ { opacity: 0.6; font.pixelSize: 12; text: weather.imperial ? qsTr("The arrows point where the wind carries your scent. Speeds in mph.") : qsTr("The arrows point where the wind carries your scent. Speeds in km/h.") }
        }

        Loader { id: water; active: root.fishing; visible: active; Layout.fillWidth: true; sourceComponent: TidePanel {} }

        ColumnLayout {
            visible: root.placed
            Layout.fillWidth: true
            spacing: 8
            Title { text: qsTr("The week"); small: true }
            GridLayout {
                Layout.fillWidth: true
                Layout.maximumWidth: 820
                columns: 4
                columnSpacing: 20
                rowSpacing: 8
                Repeater {
                    // A row is four cells, so each cell knows its day and its part.
                    model: {
                        weather.days
                        const cells = []
                        if (root.placed && light.midnight > 0) for (let i = 0; i < 7; ++i) {
                            const sun = light.at(light.midnight + i * 86400000), usual = sun.rise > 0 && sun.set > sun.rise
                            cells.push({ text: weather.dayName(sun.start, "ddd d MMM") }, { text: !usual ? "–" : root.fishing ? light.span(sun.rise, sun.set) : root.legal(sun) },
                                { text: sun.feeding.filter(f => f.major).map(f => light.span(f.from, f.to)).join(",  ") }, { rating: sun.rating })
                        }
                        return translator.language ? cells : []
                    }
                    Item {
                        id: cell
                        required property var modelData
                        required property int index
                        Layout.fillWidth: index % 4 === 2
                        implicitWidth: modelData.rating ? 48 : words.implicitWidth
                        implicitHeight: 20
                        Label { id: words; anchors.baseline: parent.bottom; anchors.baselineOffset: -5; text: cell.modelData.text || ""; opacity: cell.index % 4 === 0 ? 1 : 0.8 }
                        Rating { visible: !!cell.modelData.rating; anchors.verticalCenter: parent.verticalCenter; value: cell.modelData.rating || 0 }
                    }
                }
            }
            Text_ {
                opacity: 0.6
                font.pixelSize: 12
                text: (root.fishing ? qsTr("Sunrise to sunset, the major feeding times, and how strong the day is held to be.") : qsTr("Shooting light, the major feeding times, and how strong the day is held to be.")) + " "
                    + qsTr("Feeding times follow the Moon overhead and underfoot. That is anglers' and hunters' tradition; the science is thin. Dawn and dusk are the surer bet.")
            }
        }

        Seasons { id: seasons; fishing: root.fishing; today: light.wall || win.minute; Layout.fillWidth: true }
    }
}
