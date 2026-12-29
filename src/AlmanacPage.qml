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

    function nameOf(event) { return event.kind === "sabbat" ? names[event.key].name : glossary.entry(event.key).name }
    // The holiday or moon in a box, with its day.
    function explain(event) { info.show(event.key, date(event.ms, "d MMMM yyyy") + ", " + wait(event.ms)) }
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
    readonly property bool tracking: win.foreground && win.page <= 3
    onTrackingChanged: if (tracking) now = Date.now()
    Timer {
        interval: {
            const d = new Date(root.now)
            return new Date(d.getFullYear(), d.getMonth(), d.getDate() + 1).getTime() - root.now
        }
        running: root.tracking
        repeat: true
        onTriggered: root.now = Date.now()
    }

    // The tree stands still at the right while the page scrolls past it. A narrow
    // page has no room for it, and line pictures don't go with it.
    readonly property bool scenic: !look.linePictures && width >= 760
    readonly property real scene: Math.min(560, width * 0.42)
    Loader {
        parent: root
        z: -1
        active: root.scenic && root.visible
        anchors { right: parent.right; top: parent.top; bottom: parent.bottom }
        width: root.scene
        sourceComponent: Tree { objectName: "tree"; now: win.minute; south: root.south }
    }

    ColumnLayout {
        id: column
        x: 28
        y: 28
        width: root.width - (root.scenic ? 28 + root.scene * 0.9 : 56)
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
                color: phaseHover.hovered ? theme.accent : theme.foreground
                HoverHandler { id: phaseHover; cursorShape: Qt.PointingHandCursor }
                TapHandler { onTapped: info.show(Year.phaseKey(root.now)) }
                text: qsTr("%1, %2% lit").arg(glossary.entry(Year.phaseKey(root.now)).name).arg(Year.litPercent(root.now).toLocaleString(Qt.locale(), 'f', 0))
            }
        }

        Label {
            objectName: "waterToday"
            readonly property var list: win.minute > 0 ? journal.plants.filter(p => journal.due(p, weather.past.concat(weather.days)).days <= 0).map(p => p.name) : []
            visible: list.length > 0
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignLeft
            wrapMode: Text.Wrap
            textFormat: Text.PlainText
            color: "#5f9fd0"
            font.underline: waterHover.hovered
            text: qsTr("Water today: %1").arg(list.slice(0, 8).join(", ") + (list.length > 8 ? " …" : ""))
            HoverHandler { id: waterHover; cursorShape: Qt.PointingHandCursor }
            TapHandler { onTapped: win.go("garden") }
        }

        Loader {
            active: root.visible && weather.days.length > 0
            visible: active
            Layout.fillWidth: true
            source: "qrc:/Forecast.qml"
        }
        PixelButton {
            objectName: "askTown"
            visible: !weather.place.name
            text: qsTr("Pick a town for weather and planting")
            onClicked: win.go("weather")
        }

        GridLayout {
            Layout.fillWidth: true
            columnSpacing: 24
            rowSpacing: 12
            columns: column.width < 620 ? 1 : 2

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
                PixelButton {
                    objectName: "moreAbout"
                    text: qsTr("More about %1").arg(root.names[root.chosen].name)
                    onClicked: root.explain(root.shown)
                }
            }
        }

        Title { text: qsTr("Coming up"); small: true }
        ColumnLayout {
            Layout.fillWidth: true
            spacing: 8
            Repeater {
                model: root.coming
                RowLayout {
                    id: line
                    required property var modelData
                    objectName: "coming." + modelData.key
                    Layout.fillWidth: true
                    spacing: 16
                    HoverHandler { id: over; cursorShape: Qt.PointingHandCursor }
                    TapHandler { onTapped: root.explain(line.modelData) }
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
                        font.underline: over.hovered
                        elide: Text.ElideRight
                    }
                    Label { text: root.wait(line.modelData.ms); opacity: 0.7 }
                }
            }
        }
    }
}
