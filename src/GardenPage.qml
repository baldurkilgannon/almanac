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
    readonly property bool typing: field.activeFocus
    readonly property bool placed: !!weather.place.name
    property bool changing: false
    readonly property var climate: weather.climate
    readonly property bool frosty: climate.lastFrost !== undefined
    readonly property var jobs: Garden.jobs(now, climate, 21)
    readonly property string sign: Garden.moonSign(Moon.sign("moon", now))

    readonly property var crops: ({
        tomato: qsTr("Tomatoes"), pepper: qsTr("Peppers"), aubergine: qsTr("Eggplant"), basil: qsTr("Basil"),
        cucumber: qsTr("Cucumbers"), squash: qsTr("Squash"), pumpkin: qsTr("Pumpkins"), melon: qsTr("Melons"),
        okra: qsTr("Okra"), corn: qsTr("Sweet corn"), bean: qsTr("Beans"), sunflower: qsTr("Sunflowers"),
        pea: qsTr("Peas"), lettuce: qsTr("Lettuce"), spinach: qsTr("Spinach"), kale: qsTr("Kale"),
        chard: qsTr("Chard"), parsley: qsTr("Parsley"), cabbage: qsTr("Cabbage"), broccoli: qsTr("Broccoli"),
        carrot: qsTr("Carrots"), beet: qsTr("Beets"), radish: qsTr("Radishes"), onion: qsTr("Onion sets"),
        potato: qsTr("Potatoes"), garlic: qsTr("Garlic")
    })
    readonly property var kinds: [
        { job: "start", title: qsTr("Start indoors") },
        { job: "sow", title: qsTr("Sow outside") },
        { job: "plant", title: qsTr("Plant out") }
    ]

    function date(ms) { return translator.language ? new Date(ms).toLocaleString(Qt.locale(), "d MMMM") : "" }
    function yearDay(day) { return date(new Date(2027, 0, day).getTime()) }
    function pick(place) {
        weather.choose(place)
        field.clear()
        changing = false
        field.focus = false
    }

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
                    objectName: "place"
                    visible: root.placed
                    textFormat: Text.PlainText
                    opacity: 0.75
                    text: root.placed ? [weather.place.name, weather.place.region].filter(s => !!s).join(", ") : ""
                }
            }
            Choice {
                visible: root.placed
                objectName: "units"
                options: [{ value: false, label: "°C" }, { value: true, label: "°F" }]
                value: weather.imperial
                onChosen: value => weather.imperial = value
            }
            Button {
                visible: root.placed
                text: root.changing ? qsTr("Cancel") : qsTr("Change town")
                Material.roundedScale: theme.radius
                onClicked: { root.changing = !root.changing; if (root.changing) field.forceActiveFocus() }
            }
        }

        // Picking a town. What is sent where is said before anything is.
        ColumnLayout {
            visible: !root.placed || root.changing
            Layout.fillWidth: true
            spacing: 12
            Text_ {
                text: qsTr("Pick your town for the forecast, frost dates and what to plant. Its name and rough position are sent to open-meteo.com, a free weather service. Nothing is sent until you search or pick.")
            }
            RowLayout {
                Layout.fillWidth: true
                spacing: 12
                TextField {
                    id: field
                    objectName: "town"
                    Layout.fillWidth: true
                    Layout.maximumWidth: 360
                    maximumLength: 80
                    placeholderText: qsTr("Town")
                    font.family: win.font.family
                    onAccepted: weather.search(text)
                    Keys.onEscapePressed: { focus = false; root.changing = false }
                }
                Button {
                    text: qsTr("Search")
                    enabled: field.text.trim().length > 1
                    Material.roundedScale: theme.radius
                    onClicked: weather.search(field.text)
                }
                Button {
                    readonly property var known: weather.omarchyPlace()
                    visible: !!known.name
                    text: known.name ? qsTr("Use %1").arg(known.name) : ""
                    Material.roundedScale: theme.radius
                    onClicked: root.pick(known)
                }
                Item { Layout.fillWidth: true }
            }
            Text_ { visible: weather.nothingFound; text: qsTr("No town by that name.") }
            Repeater {
                model: weather.found
                Button {
                    id: result
                    required property int index
                    required property var modelData
                    objectName: "found." + index
                    flat: true
                    Material.roundedScale: theme.radius
                    contentItem: Label {
                        textFormat: Text.PlainText
                        text: result.modelData.name + (result.modelData.region ? "  ·  " + result.modelData.region : "")
                        verticalAlignment: Text.AlignVCenter
                    }
                    onClicked: root.pick(modelData)
                }
            }
            Button {
                visible: root.placed
                text: qsTr("Forget my town")
                flat: true
                Material.roundedScale: theme.radius
                onClicked: { root.changing = false; weather.forget() }
            }
        }

        RowLayout {
            visible: root.placed && weather.problem !== ""
            Layout.fillWidth: true
            Text_ { textFormat: Text.PlainText; color: theme.colors.red || theme.foreground; text: qsTr("Couldn't get the weather: %1").arg(weather.problem) }
            Button { text: qsTr("Try again"); Material.roundedScale: theme.radius; onClicked: weather.refresh(true) }
        }
        Label { visible: root.placed && weather.busy && weather.days.length === 0; text: qsTr("Asking for the weather…"); opacity: 0.7 }

        Forecast { visible: root.placed && weather.days.length > 0; Layout.fillWidth: true }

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
                            Text_ { text: root.crops[job.modelData.key] }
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
                    Text_ { text: root.crops[next.modelData.key] }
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
                    + (root.sign === "fertile" ? " " + qsTr("It is in a water sign, held to be fertile.") : root.sign === "barren" ? " " + qsTr("It is in a dry sign, held to be barren.") : "")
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
