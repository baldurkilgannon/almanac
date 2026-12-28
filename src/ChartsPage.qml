import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts
import "astro/Chart.mjs" as Chart
import "astro/Synastry.mjs" as Synastry

// Everybody's charts on the left; one of them, or two compared, on the right.
Item {
    id: root

    property string chosen: ""
    property string otherId: ""
    property bool comparing: false
    // "", "form" or "famous".
    property string mode: ""
    property bool formYou: false
    property var formPerson: null
    property bool removing: false

    readonly property var people: charts.people
    readonly property var person: people.find(p => p.id === chosen) || people[0] || null
    readonly property var others: people.filter(p => person && p.id !== person.id)
    readonly property var other: others.find(p => p.id === otherId) || others[0] || null
    readonly property bool haveYou: people.some(p => p.you)
    readonly property var chart: chartOf(person)
    readonly property var otherChart: comparing ? chartOf(other) : null
    readonly property var sheet: side.item
    readonly property bool typing: mode !== "" && !!sheet && sheet.typing === true
    readonly property var look_: backend.plugins.horoscope.settings

    // Either of them is a child.
    readonly property bool family: [person, other].some(p => p && Chart.DAY * 365.25 * 18 > Date.now() - p.ms)
    readonly property var links: chart && otherChart ? Synastry.aspects(chart, otherChart, family) : []
    readonly property var levels: chart && otherChart ? Synastry.levels(chart, otherChart, links, family) : []

    function chartOf(p) { return p && p.complete ? Chart.natal(p) : null }
    function nameOf(p) { return p.you ? qsTr("You") : p.name }
    function bodyKey(body) { return body === "Ascendant" ? "ascendant" : body === "Midheaven" ? "midheaven" : "planet." + body.toLowerCase() }
    function bodyName(body) { return glossary.entry(bodyKey(body)).name }
    function signName(lon) { return glossary.entry("sign." + Chart.signOf(lon)).name }
    function whose(p, body) { return p.you ? qsTr("your %1").arg(bodyName(body)) : qsTr("%1's %2").arg(p.name).arg(bodyName(body)) }
    function upper(s) { return s.charAt(0).toUpperCase() + s.slice(1) }
    function born(p) {
        const d = p.date.split("-")
        const day = translator.language ? new Date(d[0], d[1] - 1, d[2]).toLocaleString(Qt.locale(), "d MMMM yyyy") : ""
        return [day, p.time, p.place].filter(s => s !== "").join("  ·  ")
    }
    function step(by) {
        if (mode !== "" || people.length === 0) return
        choose(people[Math.max(0, Math.min(people.length - 1, people.findIndex(p => p.id === person.id) + by))].id)
    }
    function choose(id) { chosen = id; mode = ""; removing = false; reading.contentY = 0 }
    function edit(you, p) { formYou = you; formPerson = p; mode = ""; mode = "form" }
    function compare() { if (others.length > 0 && mode === "") comparing = !comparing }

    Connections {
        target: charts
        function onAdded(id) { root.choose(id) }
    }

    component Text_: Label {
        Layout.fillWidth: true
        horizontalAlignment: Text.AlignLeft
        wrapMode: Text.Wrap
        textFormat: Text.PlainText
        lineHeight: 1.25
    }
    Pairs { id: pairs }

    RowLayout {
        anchors.fill: parent
        anchors.margins: 28
        spacing: 28

        ColumnLayout {
            Layout.preferredWidth: 210
            Layout.maximumWidth: 210
            Layout.fillHeight: true
            spacing: 10
            Title { text: qsTr("Charts") }
            ListView {
                objectName: "people"
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.topMargin: 6
                clip: true
                spacing: 2
                boundsBehavior: Flickable.StopAtBounds
                model: root.people
                delegate: Rectangle {
                    id: entry
                    required property var modelData
                    objectName: "person." + modelData.id
                    width: ListView.view.width
                    height: lines.implicitHeight + 18
                    radius: Math.min(4, theme.radius)
                    color: root.person && root.mode === "" && modelData.id === root.person.id ? theme.colors.selection : "transparent"
                    Column {
                        id: lines
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.margins: 12
                        anchors.verticalCenter: parent.verticalCenter
                        spacing: 2
                        Label { width: parent.width; horizontalAlignment: Text.AlignLeft; textFormat: Text.PlainText; text: root.nameOf(entry.modelData); elide: Text.ElideRight }
                        Label {
                            width: parent.width
                            horizontalAlignment: Text.AlignLeft
                            font.pixelSize: 12
                            opacity: 0.65
                            text: entry.modelData.complete ? root.signName(Chart.longitude("Sun", entry.modelData.ms)) : qsTr("Town missing")
                        }
                    }
                    MouseArea { anchors.fill: parent; onClicked: root.choose(entry.modelData.id) }
                }
            }
            Button { objectName: "addYou"; visible: !root.haveYou; Layout.fillWidth: true; text: qsTr("Add yourself"); Material.roundedScale: theme.radius; onClicked: root.edit(true, null) }
            Button { objectName: "addPerson"; Layout.fillWidth: true; text: qsTr("Add somebody"); Material.roundedScale: theme.radius; onClicked: root.edit(false, null) }
            Button { objectName: "addFamous"; Layout.fillWidth: true; text: qsTr("Somebody famous"); Material.roundedScale: theme.radius; onClicked: root.mode = "famous" }
        }

        Flickable {
            id: reading
            Layout.fillWidth: true
            Layout.fillHeight: true
            contentHeight: column.implicitHeight
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.vertical: ScrollBar {}

            ColumnLayout {
                id: column
                width: reading.width - 14
                spacing: 18

                Loader {
                    id: side
                    Layout.fillWidth: true
                    active: root.mode !== ""
                    visible: active
                    sourceComponent: root.mode === "form" ? form : famous
                }
                Component {
                    id: form
                    PersonForm { you: root.formYou; person: root.formPerson; onSaved: id => root.choose(id); onCancelled: root.mode = "" }
                }
                Component { id: famous; FamousSearch { onCancelled: root.mode = "" } }

                Text_ {
                    visible: root.mode === "" && !root.person
                    text: qsTr("Add yourself, then friends, family or somebody famous, and compare any two of you.")
                }

                ColumnLayout {
                    visible: root.mode === "" && !!root.person
                    Layout.fillWidth: true
                    spacing: 18

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 8
                        Choice {
                            objectName: "chartTab"
                            visible: root.others.length > 0
                            options: [{ value: false, label: qsTr("Chart") }, { value: true, label: qsTr("Compatibility") }]
                            value: root.comparing
                            onChosen: value => root.comparing = value
                        }
                        Item { Layout.fillWidth: true }
                        Button { objectName: "editPerson"; visible: !root.comparing; flat: true; text: qsTr("Edit"); Material.roundedScale: theme.radius; onClicked: root.edit(root.person.you, root.person) }
                        Button { objectName: "removePerson"; visible: !root.comparing && !!root.person && !root.person.you; flat: true; text: qsTr("Remove"); Material.roundedScale: theme.radius; onClicked: root.removing = true }
                    }
                    RowLayout {
                        visible: root.removing && !root.comparing
                        Layout.fillWidth: true
                        spacing: 8
                        Text_ { text: root.person ? qsTr("Remove %1 and their birth details?").arg(root.nameOf(root.person)) : "" }
                        Button { objectName: "reallyRemove"; text: qsTr("Remove"); Material.roundedScale: theme.radius; onClicked: { const id = root.person.id; root.choose(""); charts.remove(id) } }
                        Button { text: qsTr("Keep"); flat: true; Material.roundedScale: theme.radius; onClicked: root.removing = false }
                    }

                    // One chart.
                    ColumnLayout {
                        visible: !root.comparing
                        Layout.fillWidth: true
                        spacing: 18
                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 6
                            Title { objectName: "personTitle"; Layout.fillWidth: true; textFormat: Text.PlainText; text: root.person ? root.nameOf(root.person) : "" }
                            Text_ { opacity: 0.75; text: root.person ? root.born(root.person) : "" }
                        }
                        ColumnLayout {
                            objectName: "incomplete"
                            visible: !!root.person && !root.chart
                            Layout.fillWidth: true
                            spacing: 10
                            Text_ { text: qsTr("The town's position is missing from these details, so the chart can't be worked out exactly. Pick the town again to put it right.") }
                            Button { text: qsTr("Pick the town"); Material.roundedScale: theme.radius; onClicked: root.edit(root.person.you, root.person) }
                        }
                        GridLayout {
                            visible: !!root.chart
                            Layout.fillWidth: true
                            columns: column.width < 660 ? 1 : 2
                            columnSpacing: 28
                            rowSpacing: 18
                            Loader {
                                active: !!root.chart && !root.comparing
                                Layout.alignment: Qt.AlignHCenter | Qt.AlignTop
                                Layout.preferredWidth: Math.min(340, column.width)
                                Layout.preferredHeight: Math.min(340, column.width)
                                sourceComponent: ChartWheel { objectName: "chartWheel"; chart: root.chart; elementColors: root.look_.wheelColors === "elements"; lines: root.look_.lines !== false }
                            }
                            ColumnLayout {
                                Layout.fillWidth: true
                                Layout.alignment: Qt.AlignTop
                                spacing: 5
                                Repeater {
                                    model: !root.chart ? [] : root.chart.planets.concat(root.chart.timeKnown ? [{ body: "Ascendant", lon: root.chart.ascendant }, { body: "Midheaven", lon: root.chart.midheaven }] : [])
                                    RowLayout {
                                        id: place
                                        required property var modelData
                                        objectName: "place." + modelData.body
                                        readonly property string text: root.signName(modelData.lon)
                                        Layout.fillWidth: true
                                        spacing: 8
                                        Label {
                                            Layout.preferredWidth: 100
                                            horizontalAlignment: Text.AlignLeft
                                            text: root.bodyName(place.modelData.body)
                                            font.underline: bodyHover.hovered
                                            HoverHandler { id: bodyHover; cursorShape: Qt.PointingHandCursor }
                                            TapHandler { onTapped: info.show(root.bodyKey(place.modelData.body)) }
                                        }
                                        Label {
                                            Layout.fillWidth: true
                                            horizontalAlignment: Text.AlignLeft
                                            elide: Text.ElideRight
                                            text: Math.floor(place.modelData.lon % 30).toLocaleString(Qt.locale(), "f", 0) + "° " + place.text + (place.modelData.retrograde ? " ℞" : "")
                                            font.underline: signHover.hovered
                                            HoverHandler { id: signHover; cursorShape: Qt.PointingHandCursor }
                                            TapHandler { onTapped: info.show("sign." + Chart.signOf(place.modelData.lon)) }
                                        }
                                        Label {
                                            visible: !!root.chart && root.chart.timeKnown && place.modelData.body !== "Ascendant"
                                            text: root.chart ? glossary.entry("house." + Chart.houseOf(root.chart, place.modelData.lon)).name : ""
                                            opacity: 0.65
                                            font.underline: houseHover.hovered
                                            HoverHandler { id: houseHover; cursorShape: Qt.PointingHandCursor }
                                            TapHandler { onTapped: info.show("house." + Chart.houseOf(root.chart, place.modelData.lon)) }
                                        }
                                    }
                                }
                                Text_ {
                                    visible: !!root.chart && !root.chart.timeKnown
                                    Layout.topMargin: 8
                                    opacity: 0.65
                                    font.pixelSize: 12
                                    text: qsTr("Without a birth time there are no houses or rising sign.") + (root.chart && !root.chart.moonCertain ? " " + qsTr("The Moon changed sign that day, so its sign is a guess.") : "")
                                }
                            }
                        }
                        Repeater {
                            model: !root.chart ? [] : ["Sun", "Moon", "Ascendant", "Mercury", "Venus", "Mars", "Jupiter", "Saturn"].filter(b => b !== "Ascendant" || root.chart.timeKnown)
                                .map(b => ({ body: b, lon: b === "Ascendant" ? root.chart.ascendant : root.chart.planets.find(p => p.body === b).lon }))
                                .filter(p => charts.words["natal." + p.body + "." + Chart.signOf(p.lon)])
                            ColumnLayout {
                                id: meaning
                                required property var modelData
                                Layout.fillWidth: true
                                spacing: 4
                                Title { Layout.fillWidth: true; small: true; text: qsTr("%1 in %2").arg(root.bodyName(meaning.modelData.body)).arg(root.signName(meaning.modelData.lon)) }
                                Text_ { opacity: 0.65; font.pixelSize: 12; text: charts.words["about." + meaning.modelData.body] || "" }
                                Text_ { text: charts.words["natal." + meaning.modelData.body + "." + Chart.signOf(meaning.modelData.lon)] }
                            }
                        }
                        Text_ {
                            visible: !!root.chart && !!root.person && !root.person.you
                            opacity: 0.65
                            font.pixelSize: 12
                            text: qsTr("“You” in these texts is the person whose chart it is.")
                        }
                    }

                    // Two compared.
                    ColumnLayout {
                        visible: root.comparing && !!root.other
                        Layout.fillWidth: true
                        spacing: 18
                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 12
                            Title { objectName: "pairTitle"; textFormat: Text.PlainText; Layout.maximumWidth: 300; elide: Text.ElideRight; wrapMode: Text.NoWrap; text: root.person ? qsTr("%1 and").arg(root.nameOf(root.person)) : "" }
                            ComboBox {
                                id: with_
                                objectName: "compareWith"
                                Layout.fillWidth: true
                                Layout.maximumWidth: 300
                                model: root.others.map(p => root.nameOf(p))
                                currentIndex: root.other ? root.others.findIndex(p => p.id === root.other.id) : -1
                                font.family: win.font.family
                                onActivated: index => {
                                    root.otherId = root.others[index].id
                                    currentIndex = Qt.binding(() => root.other ? root.others.findIndex(p => p.id === root.other.id) : -1)
                                }
                            }
                            Item { Layout.fillWidth: true }
                        }
                        Text_ { visible: !root.chart || !root.otherChart; text: qsTr("One of you has no town yet. Pick it on the Chart tab first.") }
                        ColumnLayout {
                            visible: !!root.chart && !!root.otherChart
                            Layout.fillWidth: true
                            spacing: 18
                            GridLayout {
                                Layout.fillWidth: true
                                columns: column.width < 560 ? 1 : 2
                                columnSpacing: 28
                                rowSpacing: 18
                                ColumnLayout {
                                    spacing: 8
                                    Loader {
                                        active: !!root.chart && !!root.otherChart
                                        Layout.preferredWidth: Math.min(column.width < 640 ? 310 : 340, column.width)
                                        Layout.preferredHeight: Math.min(column.width < 640 ? 310 : 340, column.width)
                                        sourceComponent: ChartWheel { objectName: "pairWheel"; chart: root.chart; other: root.otherChart; elementColors: root.look_.wheelColors === "elements"; lines: root.look_.lines !== false }
                                    }
                                    Text_ { Layout.maximumWidth: Math.min(column.width < 640 ? 310 : 340, column.width); opacity: 0.65; font.pixelSize: 12; text: root.person && root.other ? qsTr("Inside: %1. Outside: %2.").arg(root.nameOf(root.person)).arg(root.nameOf(root.other)) : "" }
                                }
                                ColumnLayout {
                                    Layout.fillWidth: true
                                    Layout.alignment: Qt.AlignTop
                                    spacing: 14
                                    Repeater {
                                        model: root.levels
                                        ColumnLayout {
                                            id: level
                                            required property var modelData
                                            objectName: "level." + modelData.side
                                            readonly property int value: modelData.level
                                            Layout.fillWidth: true
                                            spacing: 5
                                            RowLayout {
                                                Layout.fillWidth: true
                                                Label { Layout.fillWidth: true; horizontalAlignment: Text.AlignLeft; text: pairs.sides[level.modelData.side].name }
                                                Label { opacity: 0.75; text: level.value ? pairs.levels[level.value] : qsTr("Needs both birth times") }
                                            }
                                            Row {
                                                visible: level.value > 0
                                                spacing: 4
                                                Repeater {
                                                    model: 5
                                                    Rectangle { required property int index; width: 40; height: 10; color: index < level.value ? theme.accent : Qt.alpha(theme.foreground, 0.15) }
                                                }
                                            }
                                            Text_ { opacity: 0.65; font.pixelSize: 12; text: pairs.sides[level.modelData.side].about }
                                        }
                                    }
                                    Text_ { opacity: 0.65; font.pixelSize: 12; text: qsTr("Measured against couples picked at random. This is tradition, not science, and a low bar doesn't make a bad match.") }
                                }
                            }
                            Text_ {
                                objectName: "sunPair"
                                text: {
                                    if (!root.chart || !root.otherChart) return ""
                                    const e = [root.chart, root.otherChart].map(c => Math.floor(c.planets[0].lon / 30) % 4).sort()
                                    return pairs.elements[e.join("-")]
                                }
                            }
                            Title { small: true; text: qsTr("Between you") }
                            Text_ { visible: root.links.length === 0; text: qsTr("No close links, which leaves the two of you free to make your own.") }
                            Repeater {
                                model: root.links.slice(0, 8)
                                ColumnLayout {
                                    id: link
                                    required property int index
                                    required property var modelData
                                    objectName: "link." + index
                                    Layout.fillWidth: true
                                    spacing: 4
                                    Text_ {
                                        color: link.modelData.tone === "easy" ? theme.accent : (theme.colors.red || theme.foreground)
                                        text: root.person && root.other ? root.upper([root.whose(root.person, link.modelData.a), pairs.aspects[link.modelData.name], root.whose(root.other, link.modelData.b)].join(" ")) : ""
                                    }
                                    Text_ { text: pairs.texts[link.modelData.pair][link.modelData.tone] }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
