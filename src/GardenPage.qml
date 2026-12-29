import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts
import "Garden.js" as Garden
import "Moon.js" as Moon

// The town, its weather, its frost dates, and what they say to plant.
Flickable {
    id: root

    required property real now
    readonly property bool typing: mine.typing
    function grow(key) { mine.add(key) }
    // The form is above the list, maybe out of sight.
    Connections {
        target: mine
        function onEditingChanged() { if (mine.editing && root.contentY > column.y + mine.y) root.contentY = column.y + mine.y }
    }
    readonly property bool placed: !!weather.place.name
    readonly property var climate: weather.climate
    readonly property bool frosty: climate.lastFrost !== undefined
    readonly property var jobs: Garden.jobs(now, climate, 21)
    readonly property string sign: Garden.moonSign(Moon.sign("moon", now))

    readonly property var kinds: [
        { job: "start", title: qsTr("Start indoors") },
        { job: "sow", title: qsTr("Sow outside") },
        { job: "plant", title: qsTr("Plant out") }
    ]

    function date(ms) { return translator.language ? new Date(ms).toLocaleString(Qt.locale(), "d MMMM") : "" }
    function yearDay(day) { return date(new Date(2027, 0, day).getTime()) }
    contentHeight: column.implicitHeight + 56
    boundsBehavior: Flickable.StopAtBounds
    ScrollBar.vertical: ScrollBar {}

    component Text_: Label {
        Layout.fillWidth: true
        horizontalAlignment: Text.AlignLeft
        wrapMode: Text.Wrap
    }

    ColumnLayout {
        id: column
        x: 28
        y: 28
        width: root.width - 56
        spacing: 20

        RowLayout {
            Layout.fillWidth: true
            spacing: 16
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 6
                Title { Layout.fillWidth: true; text: qsTr("Garden") }
                Text_ {
                    objectName: "gardenPlace"
                    visible: root.placed
                    textFormat: Text.PlainText
                    opacity: 0.75
                    text: root.placed ? [weather.place.name, weather.place.region].filter(s => !!s).join(", ") : ""
                }
            }
            PixelButton {
                text: root.placed ? qsTr("Weather") : qsTr("Pick a town")
                onClicked: win.go("weather")
            }
        }
        Text_ {
            readonly property var frost: weather.days.find(d => d.low <= 0)
            visible: !!frost
            color: "#5f9fd0"
            text: frost ? qsTr("Frost on %1: down to %2. Cover anything tender.")
                .arg(weather.dayName(frost.date, "dddd")).arg(Garden.degrees(frost.low, weather.imperial).toLocaleString(Qt.locale(), "f", 0) + "°") : ""
        }
        MyPlants { id: mine; objectName: "myPlants"; Layout.fillWidth: true }
        Loader {
            active: root.visible && root.placed
            visible: active
            Layout.fillWidth: true
            source: "qrc:/GardenDay.qml"
        }
        ColumnLayout {
            visible: root.placed && !!root.climate.years
            Layout.fillWidth: true
            spacing: 8
            Title { text: qsTr("Frost and zone"); small: true }
            Text_ {
                objectName: "frostDates"
                visible: root.frosty
                lineHeight: 1.25
                text: root.frosty ? qsTr("Last frost: usually %1, and by %2 nine years in ten.").arg(root.yearDay(root.climate.lastFrost)).arg(root.yearDay(root.climate.lastFrostLate))
                    + "\n" + qsTr("First frost: usually %1, but as early as %2 one year in ten.").arg(root.yearDay(root.climate.firstFrost)).arg(root.yearDay(root.climate.firstFrostEarly)) : ""
            }
            Text_ { visible: !root.frosty; text: qsTr("Frost is rare here, so there are no frost dates to plant by. Heat and rain matter more.") }
            Text_ {
                objectName: "zone"
                text: qsTr("Growing zone: about %1").arg(root.climate.zone || "")
                font.underline: zoneHover.hovered
                HoverHandler { id: zoneHover; cursorShape: Qt.PointingHandCursor }
                TapHandler { onTapped: info.show("zone") }
            }
            Text_ {
                opacity: 0.6
                font.pixelSize: 12
                text: qsTr("Worked out from the last %Ln years. Gardens in dips and valleys can be colder than the town.", "", root.climate.years || 0)
            }
        }

        ColumnLayout {
            visible: root.placed && root.frosty
            Layout.fillWidth: true
            spacing: 12
            Title { text: qsTr("To do now"); small: true }
            Text_ { objectName: "idle"; visible: !root.jobs.some(j => j.open); opacity: 0.75; text: qsTr("Nothing to sow or plant this week.") }
            Repeater {
                model: root.kinds
                ColumnLayout {
                    id: kind
                    required property var modelData
                    readonly property var list: root.jobs.filter(j => j.open && j.job === modelData.job)
                    visible: list.length > 0
                    Layout.fillWidth: true
                    spacing: 4
                    Label {
                        text: kind.modelData.title
                        color: theme.accent
                        font.underline: kindHover.hovered
                        HoverHandler { id: kindHover; cursorShape: Qt.PointingHandCursor }
                        TapHandler { onTapped: info.show({ start: "startIndoors", sow: "sowOutside", plant: "plantOut" }[kind.modelData.job]) }
                    }
                    Repeater {
                        model: kind.list
                        RowLayout {
                            id: job
                            required property var modelData
                            Layout.fillWidth: true
                            Text_ {
                                text: glossary.crops[job.modelData.key]
                                color: theme.accent
                                TapHandler { onTapped: info.show("plant." + job.modelData.key) }
                            }
                            Label { text: qsTr("until %1").arg(root.date(job.modelData.to)); opacity: 0.7 }
                        }
                    }
                }
            }
            Title { visible: soon.count > 0; text: qsTr("In the next three weeks"); small: true }
            Repeater {
                id: soon
                model: root.jobs.filter(j => !j.open)
                RowLayout {
                    id: next
                    required property var modelData
                    Layout.fillWidth: true
                    Text_ {
                        text: glossary.crops[next.modelData.key]
                        color: theme.accent
                        TapHandler { onTapped: info.show("plant." + next.modelData.key) }
                    }
                    Label { text: root.kinds.find(k => k.job === next.modelData.job).title; opacity: 0.7; Layout.rightMargin: 24 }
                    Label { text: qsTr("from %1").arg(root.date(next.modelData.from)); opacity: 0.7 }
                }
            }
            Text_ {
                opacity: 0.6
                font.pixelSize: 12
                text: qsTr("Counted from the frost dates alone. Where summers are very hot, go early in spring and late in autumn.")
            }
        }

        Loader {
            active: root.visible && root.placed
            visible: !!item && item.known
            Layout.fillWidth: true
            source: "qrc:/GrowsHere.qml"
        }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 8
            Title { text: qsTr("By the Moon"); small: true }
            Text_ {
                lineHeight: 1.25
                text: ({
                    above: qsTr("The Moon is growing: the old rule is to plant what crops above the ground."),
                    roots: qsTr("The Moon is shrinking: the old rule is to plant roots and bulbs."),
                    rest: qsTr("The Moon is in its last quarter: the old rule is to weed and tidy, not plant.")
                })[Garden.moonRule(Moon.phase(root.now))]
                    + (!look.astrology ? "" : root.sign === "fertile" ? " " + qsTr("It is in a water sign, held to be fertile.") : root.sign === "barren" ? " " + qsTr("It is in a dry sign, held to be barren.") : "")
            }
            Text_ { opacity: 0.6; font.pixelSize: 12; text: qsTr("This one is folklore. The frost dates come first.") }
        }

        Text_ {
            visible: root.placed
            opacity: 0.6
            font.pixelSize: 12
            textFormat: Text.StyledText
            linkColor: theme.accent
            text: qsTr("Weather data by %1").arg('<a href="https://open-meteo.com/">Open-Meteo.com</a>') + ", CC BY 4.0"
            onLinkActivated: link => Qt.openUrlExternally(link)
        }
    }
}
