import QtQuick
import QtQuick.Controls
import Pixel 1.0
import "Biome.js" as Biome
import "Day.mjs" as Day
import "Moon.js" as Moon

// The tree on the Today page: the kind that grows round the town, in the season, the
// weather and the light outside the window.
Item {
    id: root

    property real now: 0
    // Without a town, the middle of the time zone will do.
    property bool south: false
    // On a television its name is larger, and this far from the edge.
    property bool tv: false
    property real inset: 12
    readonly property bool placed: !!weather.place.name
    readonly property var place: placed ? weather.place : ({ latitude: south ? -35 : 40, longitude: -new Date(now).getTimezoneOffset() / 4 })
    readonly property bool southern: place.latitude < 0
    readonly property var climate: weather.climate
    readonly property bool measured: placed && (climate.warmth || []).length === 12 && (climate.rain || []).length === 12
    readonly property string land: measured ? Biome.climate(climate.warmth, climate.rain, southern) : ""
    readonly property string tree: Biome.tree(land, place, measured ? climate.warmth : null)

    readonly property var heights: now > 0 ? Day.heights(now, place) : ({ sun: 40, moon: -10 })
    // The day of the year, and the month with its part, by the calendar.
    readonly property real day: (now - new Date(new Date(now).getFullYear(), 0, 1).getTime()) / 86400000
    readonly property real month: day / 365.25 * 12
    readonly property real warmth: measured ? Biome.between(climate.warmth, month) : 0

    readonly property real hourNow: weather.updated ? weather.townHour(now) : 0
    readonly property var hour: placed && weather.hours.find(h => h.time === hourNow) || ({})
    readonly property var sky: Biome.sky(hour.code)

    readonly property var names: ({
        whiteOak: qsTr("White oak"), sugarMaple: qsTr("Sugar maple"), englishOak: qsTr("English oak"), cherry: qsTr("Mountain cherry"), elm: qsTr("Elm"),
        cottonwood: qsTr("Cottonwood"), aspen: qsTr("Quaking aspen"), silverBirch: qsTr("Silver birch"), dwarfBirch: qsTr("Dwarf birch"),
        southernBeech: qsTr("Southern beech"), jacaranda: qsTr("Jacaranda"), mesquite: qsTr("Mesquite"), liveOak: qsTr("Southern live oak"),
        coastLiveOak: qsTr("Coast live oak"), gum: qsTr("Gum tree"), ohia: qsTr("ʻŌhiʻa lehua"), pohutukawa: qsTr("Pōhutukawa"), kapok: qsTr("Kapok"),
        umbrellaThorn: qsTr("Umbrella thorn"), stonePine: qsTr("Stone pine"), whiteSpruce: qsTr("White spruce"), norwaySpruce: qsTr("Norway spruce"),
        douglasFir: qsTr("Douglas fir"), juniper: qsTr("Juniper"), cabbagePalm: qsTr("Cabbage palm"), coconutPalm: qsTr("Coconut palm"),
        datePalm: qsTr("Date palm"), saguaro: qsTr("Saguaro")
    })

    clip: true

    // In steps, so it is only drawn again when there is something to see.
    function near(value, parts) { return Math.round(value * parts) / parts }
    TreeScene {
        objectName: "scene"
        anchors.fill: parent
        tree: root.tree
        month: root.near(Biome.season(root.day, root.climate, root.southern), 30) % 12
        lush: root.measured ? root.near(Biome.lush(Biome.between(root.climate.rain, root.month), root.warmth), 20) : -1
        snow: root.placed ? root.near(Biome.lying(root.hour, root.sky.snow, root.measured ? Biome.snow(root.warmth) : 0), 20) : -1
        cloud: root.sky.cloud
        gloom: root.sky.gloom
        fog: root.sky.fog
        sun: root.near(Math.max(-12, Math.min(14, root.heights.sun)), 2)
        moon: Math.round(Math.max(-2, Math.min(20, root.heights.moon)))
        phase: root.near(Moon.phase(root.now), 60)
        seenFromSouth: root.southern
    }

    Falling {
        id: falling
        objectName: "falling"
        visible: root.sky.rain > 0 || root.sky.snow > 0
        snow: root.sky.snow > 0
        amount: Math.max(root.sky.rain, root.sky.snow)
        // It slants the way the wind blows, seen facing north.
        drift: 2 * Math.round(Math.max(-1, Math.min(1, (root.hour.wind || 0) / 45)) * -Math.sin((root.hour.windFrom === undefined ? 270 : root.hour.windFrom) * Math.PI / 180) * (root.sky.snow > 0 ? 120 : 70))
        color: root.sky.snow > 0 ? Qt.rgba(0.95, 0.96, 0.98, 0.85) : Qt.rgba(0.68, 0.77, 0.86, 0.5)
        width: parent.width
        height: parent.height + period
        property int fallen: 0
        y: fallen - period
        x: Math.round(drift * fallen / period / 2) * 2 - drift
        Timer {
            interval: root.sky.snow > 0 ? 60 : 33
            repeat: true
            running: falling.visible && win.foreground
            onTriggered: falling.fallen = (falling.fallen + (root.sky.snow > 0 ? 4 : 20)) % falling.period
        }
    }

    // What it is, once the town's climate is known.
    Label {
        objectName: "treeName"
        visible: root.measured
        anchors { right: parent.right; bottom: parent.bottom; margins: 12; rightMargin: root.inset }
        font.pixelSize: root.tv ? 14 : 11
        color: theme.foreground
        style: Text.Outline
        styleColor: theme.background
        text: root.names[root.tree] || ""
    }
}
