import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts
import "Year.js" as Year

// Today, the wheel of the year, and what is coming up.
Flickable {
    id: root

    property real now: Date.now()
    // The hemisphere is the moon plugin's setting.
    readonly property bool south: String(backend.plugins.moon.settings.hemisphere).toLowerCase() === "south"
    readonly property var points: Year.wheel(now, south)
    readonly property var coming: Year.upcoming(now, south, 9)
    readonly property var nextPoint: points.reduce((a, b) => b.ms < a.ms ? b : a)
    // Empty follows the next one.
    property string picked: ""
    readonly property string chosen: picked || nextPoint.key
    readonly property var shown: points.find(p => p.key === chosen)

    readonly property var names: ({
        yule: { name: qsTr("Yule"), text: qsTr("The winter solstice and the longest night. Evergreens, candles and a log on the fire keep the house bright until the Sun turns back.") },
        imbolc: { name: qsTr("Imbolc"), text: qsTr("The first stirring of spring, and Brigid's feast. Ewes come into milk, snowdrops open, and the house gets a good cleaning.") },
        ostara: { name: qsTr("Ostara"), text: qsTr("The spring equinox. Day and night are level and the light is winning. A time for eggs, seeds and starting things.") },
        beltane: { name: qsTr("Beltane"), text: qsTr("May Day fires, flowers and ribbons. Summer begins, cattle go out to pasture, and people dance.") },
        litha: { name: qsTr("Litha"), text: qsTr("The summer solstice and the longest day. Bonfires on the hills and herbs at their strongest, and from here the days draw in.") },
        lughnasadh: { name: qsTr("Lughnasadh"), text: qsTr("Also called Lammas, the first of the harvests. The first grain is cut and baked into bread, and there are fairs and games.") },
        mabon: { name: qsTr("Mabon"), text: qsTr("The autumn equinox and the second harvest. Day and night are level again. Apples, grapes, and thanks for what came in.") },
        samhain: { name: qsTr("Samhain"), text: qsTr("The last harvest and the old new year. The dark half begins, the dead are remembered, and a place is set for them.") }
    })
    readonly property var others: ({
        twelfthNight: qsTr("Twelfth Night"), candlemas: qsTr("Candlemas"), walpurgis: qsTr("Walpurgis Night"),
        midsummer: qsTr("Midsummer, St John's Day"), michaelmas: qsTr("Michaelmas"), allHallows: qsTr("All Hallows"),
        allSouls: qsTr("All Souls"), martinmas: qsTr("Martinmas"), stLucy: qsTr("St Lucy's Day"),
        "new": qsTr("New Moon"), full: qsTr("Full Moon"), blue: qsTr("Blue Moon"), harvest: qsTr("Harvest Moon"),
        wolf: qsTr("Wolf Moon"), snow: qsTr("Snow Moon"), worm: qsTr("Worm Moon"), pink: qsTr("Pink Moon"),
        flower: qsTr("Flower Moon"), strawberry: qsTr("Strawberry Moon"), buck: qsTr("Buck Moon"),
        sturgeon: qsTr("Sturgeon Moon"), corn: qsTr("Corn Moon"), hunter: qsTr("Hunter's Moon"),
        beaver: qsTr("Beaver Moon"), cold: qsTr("Cold Moon")
    })
    readonly property var phases: ({
        "new": qsTr("New Moon"), waxingCrescent: qsTr("Waxing crescent"), firstQuarter: qsTr("First quarter"),
        waxingGibbous: qsTr("Waxing gibbous"), full: qsTr("Full Moon"), waningGibbous: qsTr("Waning gibbous"),
        lastQuarter: qsTr("Last quarter"), waningCrescent: qsTr("Waning crescent")
    })

    function nameOf(event) { return event.kind === "sabbat" ? names[event.key].name : others[event.key] }
    // Reading the language makes dates follow a switch.
    function date(ms, format) { return translator.language ? new Date(ms).toLocaleString(Qt.locale(), format) : "" }
    function wait(ms) {
        const days = Year.daysUntil(now, ms)
        return days === 0 ? qsTr("today") : days === 1 ? qsTr("tomorrow") : qsTr("in %Ln days", "", days)
    }
    function step(by) {
        const at = points.findIndex(p => p.key === chosen)
        picked = points[(at + by + 8) % 8].key
    }

    contentHeight: column.implicitHeight + 56
    boundsBehavior: Flickable.StopAtBounds
    ScrollBar.vertical: ScrollBar {}

    // The day turns while the window is open, or while the computer sleeps.
    Timer {
        interval: Year.startOfDay(root.now) + 25 * 3600000 - root.now
        running: true
        onTriggered: root.now = Date.now()
    }
    Connections {
        target: win
        function onActiveChanged() {
            if (!win.active) return
            root.now = Date.now()
            weather.refresh()
        }
    }

    ColumnLayout {
        id: column
        x: 28
        y: 28
        width: root.width - 56
        spacing: 20

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 6
            Title {
                objectName: "today"
                Layout.fillWidth: true
                text: root.date(root.now, "dddd d MMMM")
            }
            Label {
                Layout.fillWidth: true
                horizontalAlignment: Text.AlignLeft
                wrapMode: Text.Wrap
                opacity: 0.75
                text: qsTr("%1, %2% lit").arg(root.phases[Year.phaseKey(root.now)]).arg(Year.litPercent(root.now).toLocaleString(Qt.locale(), 'f', 0))
            }
        }

        Forecast { objectName: "todayForecast"; visible: weather.days.length > 0; Layout.fillWidth: true }
        Button {
            objectName: "askTown"
            visible: !weather.place.name
            text: qsTr("Pick a town for weather and planting")
            Material.roundedScale: theme.radius
            onClicked: win.page = 1
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 24

            YearWheel {
                Layout.preferredWidth: 380
                Layout.preferredHeight: 380
                now: root.now
                points: root.points
                names: root.names
                chosen: root.chosen
                onPicked: key => root.picked = key
            }
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 10
                Title { objectName: "sabbat"; Layout.fillWidth: true; text: root.names[root.chosen].name }
                Label {
                    objectName: "sabbatDate"
                    Layout.fillWidth: true
                    horizontalAlignment: Text.AlignLeft
                    wrapMode: Text.Wrap
                    color: theme.accent
                    text: root.date(root.shown.ms, root.shown.solar ? "d MMMM yyyy, HH:mm" : "d MMMM yyyy") + "\n" + root.wait(root.shown.ms)
                }
                Label {
                    Layout.fillWidth: true
                    horizontalAlignment: Text.AlignLeft
                    wrapMode: Text.Wrap
                    lineHeight: 1.25
                    text: root.names[root.chosen].text
                }
            }
        }

        Title { text: qsTr("Coming up"); font.pixelSize: 16 }
        ColumnLayout {
            Layout.fillWidth: true
            spacing: 8
            Repeater {
                model: root.coming
                RowLayout {
                    id: line
                    required property var modelData
                    Layout.fillWidth: true
                    spacing: 16
                    Label {
                        Layout.preferredWidth: 140
                        horizontalAlignment: Text.AlignLeft
                        text: root.date(line.modelData.ms, "ddd d MMM")
                        opacity: 0.7
                    }
                    Label {
                        Layout.fillWidth: true
                        horizontalAlignment: Text.AlignLeft
                        text: root.nameOf(line.modelData)
                        color: line.modelData.kind === "sabbat" ? theme.accent : theme.foreground
                        elide: Text.ElideRight
                    }
                    Label { text: root.wait(line.modelData.ms); opacity: 0.7 }
                }
            }
        }
    }
}
