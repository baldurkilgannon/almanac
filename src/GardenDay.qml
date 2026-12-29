import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "Garden.js" as Garden
import "Outdoors.js" as Outdoors

// Today or tomorrow in the garden: when to water, and what else suits which hours.
ColumnLayout {
    id: root

    property int ahead: 0
    property var told: ({})
    readonly property var day: weather.days[ahead]
    readonly property bool known: light.usual && !!day && day.date === light.midnight && hours.length > 12
    readonly property var hours: weather.hours.filter(h => h.time >= light.midnight && h.time < light.midnight + 86400000)
    readonly property var following: weather.days[ahead + 1] || ({})
    readonly property real before: weather.days.slice(0, ahead).reduce((sum, d) => sum + d.rain, weather.rainBefore)
    readonly property bool growing: {
        const c = weather.climate
        if (c.lastFrost === undefined || c.firstFrost === undefined) return true
        const date = new Date(light.midnight), nth = (light.midnight - Date.UTC(date.getUTCFullYear(), 0, 1)) / 86400000 + 1
        return c.lastFrost < c.firstFrost ? nth >= c.lastFrost && nth < c.firstFrost : nth >= c.lastFrost || nth < c.firstFrost
    }
    readonly property var open: Garden.jobs(win.minute, weather.climate, 0).filter(j => j.open)
    readonly property var water: known ? Outdoors.watering(light.sun, hours, day.high, before, day.rain, following.rain) : ({ state: "" })
    readonly property bool watering: water.state === "water" || water.state === "cool"
    readonly property var chores: known ? Outdoors.chores(light.sun, hours, day.high, following.low === undefined ? day.low : following.low, growing,
        open.filter(j => j.job === "sow"), open.filter(j => j.job === "plant")) : []
    readonly property var texts: ({
        water: [qsTr("Water"), qsTr("Water at the roots. Leaves that get wet have the day to dry.")],
        harvest: [qsTr("Pick"), qsTr("Leaves and fruit are crispest before the day warms up.")],
        uncover: [qsTr("Uncover plants"), qsTr("Take off frost covers once it is above freezing, or plants cook under them.")],
        prune: [qsTr("Prune and tie up"), qsTr("Dew has gone, and cuts have the afternoon to dry.")],
        sow: [qsTr("Sow"), qsTr("The soil has warmed a little. In season: %1.").arg(names("sow"))],
        hoe: [qsTr("Hoe weeds"), qsTr("Dry sun finishes off what the hoe cuts.")],
        shade: [qsTr("Shade the tender ones"), qsTr("Seedlings and salads wilt in this heat.")],
        indoors: [qsTr("Clean and sharpen tools"), qsTr("Too cold for most work. The middle of the day is mildest.")],
        plant: [qsTr("Plant out"), qsTr("They get a cool night to settle in. In season: %1.").arg(names("plant"))],
        cover: [qsTr("Cover for frost"), qsTr("Do it before the ground gives up its warmth.")],
        slugs: [qsTr("Look for slugs"), qsTr("They come out as it gets damp and dark.")],
        beforeRain: [qsTr("Feed or mulch"), qsTr("Rain is likely afterwards and will wash it in.")]
    })
    readonly property var list: (watering ? [{ key: "water", from: water.best.from, to: water.best.to }] : []).concat(chores)

    function names(job) { return open.filter(j => j.job === job).slice(0, 4).map(j => glossary.crops[j.key]).join(", ") }
    function amount(mm) { return weather.imperial ? qsTr("%1 in").arg((mm / 25.4).toLocaleString(Qt.locale(), "f", 1)) : qsTr("%1 mm").arg(Math.round(mm).toLocaleString(Qt.locale(), "f", 0)) }
    spacing: 14

    Daylight { id: light; now: win.minute; ahead: root.ahead }
    Connections {
        target: outdoors
        function onReminded(message, ok) { root.told = Object.assign({}, root.told, { [message]: ok ? "set" : "failed" }) }
    }
    component Text_: Label {
        Layout.fillWidth: true
        horizontalAlignment: Text.AlignLeft
        wrapMode: Text.Wrap
    }

    SunToday { Layout.fillWidth: true; Layout.maximumWidth: 820 }
    RowLayout {
        Layout.fillWidth: true
        Title { Layout.fillWidth: true; text: qsTr("The day's work"); small: true }
        Choice {
            objectName: "gardenDay"
            options: [{ value: 0, label: qsTr("Today") }, { value: 1, label: qsTr("Tomorrow") }]
            value: root.ahead
            onChosen: value => root.ahead = value
        }
    }
    Text_ { visible: !root.known; opacity: 0.75; text: qsTr("This needs an hourly forecast for the day.") }
    Text_ {
        objectName: "watering"
        visible: root.known
        lineHeight: 1.25
        text: ({
            frozen: qsTr("No watering: it is too cold, and wet soil may freeze."),
            rain: qsTr("No watering: rain is on the way."),
            enough: qsTr("No watering: the week's rain is enough for most beds. Pots may still need some."),
            cool: qsTr("Beds rarely need water in this cool weather. If the soil is dry a finger deep, water %1.").arg(light.span(root.water.best ? root.water.best.from : 0, root.water.best ? root.water.best.to : 0)),
            water: qsTr("Best time to water: %1. Otherwise %2, early enough for leaves to dry.")
                .arg(light.span(root.water.best ? root.water.best.from : 0, root.water.best ? root.water.best.to : 0)).arg(light.span(root.water.second ? root.water.second.from : 0, root.water.second ? root.water.second.to : 0))
        })[root.water.state] || ""
    }
    Text_ {
        visible: root.watering && isFinite(root.water.short) && root.water.state === "water"
        opacity: 0.75
        text: visible ? qsTr("With the rain that fell and is forecast, beds are about %1 short of the usual %2 a week.").arg(root.amount(root.water.short)).arg(root.amount(25)) : ""
    }
    DayChart {
        objectName: "gardenChart"
        visible: root.known
        Layout.fillWidth: true
        Layout.maximumWidth: 980
        from: Math.floor(light.sun.rise / 3600000 - 1) * 3600000
        to: Math.ceil(light.sun.set / 3600000 + 2) * 3600000
        now: light.wall
        rise: light.sun.rise
        set: light.sun.set
        hours: root.hours
        bands: !root.watering ? [] : [
            { from: root.water.best.from, to: root.water.best.to, color: "#5f9fd0", label: qsTr("Water") },
            { from: root.water.second.from, to: root.water.second.to, color: "#8fb0c4", label: qsTr("Or here") }
        ].concat(root.water.avoid ? [{ from: root.water.avoid.from, to: root.water.avoid.to, color: "#c9803f", label: qsTr("Too hot to water") }] : [])
        jobs: root.chores.map(c => ({ from: c.from, to: c.to, label: root.texts[c.key][0] }))
    }
    Text_ { visible: root.known; opacity: 0.6; font.pixelSize: 12; text: qsTr("The line is the temperature and the columns the chance of rain.") }
    Repeater {
        model: root.list
        RowLayout {
            id: chore
            required property var modelData
            readonly property string message: root.texts[modelData.key][0] + " (" + light.span(modelData.from, modelData.to) + ")"
            objectName: "chore." + modelData.key
            Layout.fillWidth: true
            Layout.maximumWidth: 980
            spacing: 16
            Label { Layout.preferredWidth: 176; horizontalAlignment: Text.AlignLeft; text: light.span(chore.modelData.from, chore.modelData.to); opacity: 0.75 }
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2
                Text_ { text: root.texts[chore.modelData.key][0]; color: theme.accent }
                Text_ { text: root.texts[chore.modelData.key][1]; font.pixelSize: 12; opacity: 0.75 }
            }
            Label { visible: !!root.told[chore.message]; opacity: 0.75; text: root.told[chore.message] === "set" ? qsTr("Reminder set") : qsTr("Couldn't set it") }
            PixelButton {
                objectName: "remind." + chore.modelData.key
                visible: outdoors.canRemind && chore.modelData.from > light.wall + 60000 && root.told[chore.message] !== "set"
                flat: true
                text: qsTr("Remind me")
                onClicked: outdoors.remind(weather.real(chore.modelData.from), chore.message)
            }
        }
    }
    Text_ {
        visible: root.known && outdoors.canRemind
        opacity: 0.6
        font.pixelSize: 12
        text: outdoors.lasting ? qsTr("A reminder comes as a desktop notification, also when Almanac is closed.")
            : outdoors.boxed ? qsTr("A reminder comes as a desktop notification, also when Almanac is closed. After a restart, open Almanac once.")
            : qsTr("A reminder comes as a desktop notification, also when Almanac is closed, but not after a restart.")
    }
}
