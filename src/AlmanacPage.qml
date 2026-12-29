import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts
import "Year.js" as Year

// Today, the year as a calendar, a wheel or both, and what is coming up.
Flickable {
    id: root

    property real now: Date.now()
    // The hemisphere is the moon plugin's setting.
    readonly property bool south: String(backend.plugins.moon.settings.hemisphere).toLowerCase() === "south"
    readonly property var points: Year.wheel(now, south)
    readonly property string show: look.year
    // Whose holidays: the town's country, or else the computer's.
    readonly property string country: weather.place.country || Qt.locale().name.split("_")[1] || ""
    readonly property var coming: Year.upcoming(now, south, 9, show, country)
    // Null follows the next one.
    property var picked: null
    readonly property var shown: show === "wheel" ? point
        : picked || Year.upcoming(now, south, 40, "calendar", country).find(Year.isMain)
    // The wheel's own.
    property string pickedPoint: ""
    readonly property var point: points.find(p => p.key === pickedPoint) || points.reduce((a, b) => b.ms < a.ms ? b : a)
    onShowChanged: { picked = null; pickedPoint = "" }
    onSouthChanged: { picked = null; pickedPoint = "" }
    onCountryChanged: picked = null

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

    function about(event) { return event.kind === "sabbat" ? names[event.key] : glossary.entry(event.key) }
    function nameOf(event) { return about(event).name }
    // The holiday or moon in a box, with its day.
    function explain(event) { info.show(event.key, date(event.ms, "d MMMM yyyy") + ", " + wait(event.ms)) }
    // Reading the language makes dates follow a switch.
    function date(ms, format) { return translator.language ? new Date(ms).toLocaleString(Qt.locale(), format) : "" }
    function wait(ms) {
        const days = Year.daysUntil(now, ms)
        return days === 0 ? qsTr("today") : days === 1 ? qsTr("tomorrow") : qsTr("in %Ln days", "", days)
    }
    function step(by) {
        if (show === "wheel") {
            const at = points.findIndex(p => p.key === shown.key)
            pickedPoint = points[(at + by + 8) % 8].key
            return
        }
        picked = Year.beside(shown, by, south, show, country)
        month.turnTo(picked.ms)
    }

    // What a day is, and what the sky does on it.
    component About: ColumnLayout {
        id: about
        required property var event
        property string name: ""
        Layout.fillWidth: true
        spacing: 10

        Title { objectName: about.name + "sabbat"; Layout.fillWidth: true; text: root.nameOf(about.event) }
        Label {
            objectName: about.name + "sabbatDate"
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignLeft
            wrapMode: Text.Wrap
            color: theme.accent
            text: root.date(about.event.ms, about.event.solar ? "d MMMM yyyy, HH:mm" : "d MMMM yyyy") + "\n" + root.wait(about.event.ms)
        }
        Label {
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignLeft
            wrapMode: Text.Wrap
            lineHeight: 1.25
            textFormat: Text.PlainText
            text: root.about(about.event).text
        }
        Flow {
            objectName: about.name + "facts"
            Layout.fillWidth: true
            Layout.topMargin: 2
            spacing: 24
            Repeater {
                model: root.facts(about.event)
                Column {
                    required property var modelData
                    spacing: 3
                    Label { text: modelData[0]; font.pixelSize: 12; opacity: 0.65 }
                    Label { text: modelData[1] }
                }
            }
        }
        PixelButton {
            objectName: about.name + "moreAbout"
            Layout.topMargin: 4
            text: qsTr("More about %1").arg(root.nameOf(about.event))
            onClicked: root.explain(about.event)
        }
    }

    Daylight { id: light; now: root.now }
    function long_(minutes) { return qsTr("%1 h %2 min").arg(Math.floor(minutes / 60)).arg(minutes % 60) }
    // Pairs of a name and what it is on that day, in the town if there is one.
    function facts(event) {
        const list = [], noon = Year.startOfDay(event.ms) + 43200000, d = new Date(event.ms)
        if (light.placed) {
            const sun = light.at(Date.UTC(d.getFullYear(), d.getMonth(), d.getDate()))
            if (sun.rise > 0 && sun.set > sun.rise) {
                const minutes = Math.round((sun.set - sun.rise) / 60000)
                list.push([qsTr("Sunrise and sunset"), light.span(sun.rise, sun.set)], [qsTr("Daylight"), long_(minutes)])
                const more = light.usual ? minutes - Math.round((light.sun.set - light.sun.rise) / 60000) : 0
                if (more) list.push([qsTr("Against today"), (more > 0 ? qsTr("%1 longer") : qsTr("%1 shorter")).arg(Math.abs(more) < 60 ? qsTr("%1 min").arg(Math.abs(more)) : long_(Math.abs(more)))])
            }
        }
        list.push([qsTr("Moon"), qsTr("%1, %2% lit").arg(glossary.entry(Year.phaseKey(noon)).name).arg(Year.litPercent(noon))])
        if (event.kind === "sabbat") {
            // Between which two of the eight we are now.
            const next = points.reduce((a, b) => b.ms < a.ms ? b : a), last = Year.before(now, south)
            list.push([qsTr("Since %1").arg(names[last.key].name), qsTr("%Ln days", "", Year.daysUntil(last.ms, now))])
            if (next.key !== event.key) list.push([names[next.key].name, wait(next.ms)])
        }
        return list
    }

    contentHeight: column.implicitHeight + 56
    boundsBehavior: Flickable.StopAtBounds
    ScrollBar.vertical: ScrollBar {}

    // The day turns while the window is open, or while the computer sleeps.
    readonly property bool tracking: win.foreground && ["almanac", "weather", "garden", "animals"].includes(win.pages[win.page].key)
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
        // A card and a horoscope for the day, for those who want them.
        GridLayout {
            objectName: "forToday"
            visible: look.tarot || look.astrology
            Layout.fillWidth: true
            columns: column.width >= 640 && look.tarot && look.astrology ? 2 : 1
            columnSpacing: 32
            rowSpacing: 20
            DayCard { visible: look.tarot && !!deck; brief: true; Layout.fillWidth: true; Layout.preferredWidth: 1; Layout.alignment: Qt.AlignTop; now: root.now }
            // The astronomy comes along only for those who use it.
            Loader {
                visible: active
                active: root.visible && look.astrology
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                Layout.alignment: Qt.AlignTop
                source: "qrc:/DayReadingBrief.qml"
            }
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
            rowSpacing: root.show === "both" ? 28 : 12
            columns: column.width < 620 ? 1 : 2

            MonthCalendar {
                id: month
                objectName: "calendar"
                visible: root.show !== "wheel"
                // The same width whatever is told beside it.
                Layout.fillWidth: false
                Layout.preferredWidth: Math.min(380, column.width)
                Layout.alignment: Qt.AlignTop
                now: root.now
                south: root.south
                show: root.show
                country: root.country
                chosen: root.shown
                onPicked: event => {
                    root.picked = event
                    if (event.kind === "sabbat") root.pickedPoint = event.key
                }
            }
            YearWheel {
                objectName: "yearWheel"
                visible: root.show !== "calendar"
                Layout.row: root.show !== "both" ? 0 : parent.columns === 1 ? 2 : 1
                Layout.column: 0
                Layout.preferredWidth: 380
                Layout.preferredHeight: 380
                now: root.now
                points: root.points
                names: root.names
                chosen: root.point.key
                onPicked: key => root.pickedPoint = key
            }
            About {
                Layout.row: parent.columns === 1 ? 1 : 0
                Layout.column: parent.columns === 1 ? 0 : 1
                Layout.alignment: root.show === "wheel" ? Qt.AlignVCenter : Qt.AlignTop
                event: root.shown
            }
            // Beside the wheel, when the calendar has the first.
            About {
                name: "wheel"
                visible: root.show === "both"
                Layout.row: parent.columns === 1 ? 3 : 1
                Layout.column: parent.columns === 1 ? 0 : 1
                Layout.alignment: Qt.AlignVCenter
                event: root.point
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
                        color: Year.isMain(line.modelData) ? theme.accent : theme.foreground
                        font.underline: over.hovered
                        elide: Text.ElideRight
                    }
                    Label { text: root.wait(line.modelData.ms); opacity: 0.7 }
                }
            }
        }
    }
}
