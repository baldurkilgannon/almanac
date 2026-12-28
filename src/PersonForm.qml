import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts
import "Places.js" as Places
import "astro/Chart.mjs" as Chart

// Somebody's birth date, time and town. All of it is looked up on this computer.
ColumnLayout {
    id: root

    property bool you: false
    // Who is being changed, or null for somebody new.
    property var person: null
    property var place: person && person.zone ? { name: person.place, latitude: person.latitude, longitude: person.longitude, zone: person.zone } : null
    property var matches: []
    property string problem: ""
    property var towns: null
    readonly property bool typing: nameField.activeFocus || dateField.activeFocus || timeField.activeFocus || townField.activeFocus
    readonly property var problems: ({
        name: qsTr("Enter a name."), date: root.you ? qsTr("Enter the date as year-month-day, like 1990-05-01, from 1900 on.") : qsTr("Enter the date as year-month-day, like 1990-05-01, from 1600 on."),
        time: qsTr("Enter the time as hours and minutes, like 14:30, or leave it empty."),
        place: qsTr("Pick a town from the list. A larger town nearby works too."),
        zone: qsTr("That time didn't exist there, probably because the clocks changed. Try an hour later."),
        disk: qsTr("It couldn't be saved. Is the disk full?")
    })
    signal saved(string id)
    signal cancelled()

    function choose(town) {
        place = town
        matches = []
        townField.text = town.name
    }
    function submit() {
        if (!place && matches.length > 0) choose(matches[0])
        const details = { id: you ? "you" : person ? person.id : "", name: nameField.text, date: dateField.text, time: timeField.text, place: place || {} }
        if (you) {
            const when = charts.moment(details.date, details.time, details.place, true)
            if (when.ms !== undefined) details.sunSign = Chart.signOf(Chart.longitude("Sun", when.ms))
        }
        const answer = charts.save(details)
        problem = answer.problem || ""
        if (problem === "") saved(answer.id)
    }

    spacing: 14
    // The list is large, so it is only held while the form is open.
    Component.onCompleted: {
        towns = Places.parse(charts.towns())
        ;(you ? person && !place ? townField : dateField : nameField).forceActiveFocus()
        if (person && !place) townField.lookUp()
    }

    component Field: TextField {
        Layout.fillWidth: true
        Layout.maximumWidth: 420
        font.family: win.font.family
        onAccepted: root.submit()
        Keys.onEscapePressed: root.cancelled()
    }
    component Text_: Label {
        Layout.fillWidth: true
        horizontalAlignment: Text.AlignLeft
        wrapMode: Text.Wrap
    }

    Title { Layout.fillWidth: true; text: root.you ? qsTr("Your birth details") : root.person ? qsTr("Change birth details") : qsTr("Add somebody") }
    Text_ { opacity: 0.75; text: root.you ? qsTr("These stay on this computer. The horoscope on the bar uses them too.") : qsTr("These stay on this computer.") }
    Field { id: nameField; objectName: "personName"; visible: !root.you; maximumLength: 60; placeholderText: qsTr("Name"); text: root.person ? root.person.name : "" }
    Field { id: dateField; objectName: "personDate"; maximumLength: 10; placeholderText: qsTr("Born (year-month-day)"); text: root.person ? root.person.date : "" }
    Field { id: timeField; objectName: "personTime"; maximumLength: 5; placeholderText: qsTr("Time, 24-hour (empty if unknown)"); text: root.person ? root.person.time : "" }
    Field {
        id: townField
        objectName: "personTown"
        maximumLength: 100
        placeholderText: qsTr("Town, and state or country")
        text: root.person ? root.person.place : ""
        function lookUp() { root.matches = root.towns ? Places.search(root.towns, text, 6) : [] }
        onTextEdited: { root.place = null; lookUp() }
    }
    Text_ { visible: root.towns !== null && root.towns.text === ""; text: qsTr("The list of towns comes with the omarchy-horoscope plugin, which isn't installed.") }
    Text_ { visible: root.towns !== null && root.towns.text !== "" && !root.place && root.matches.length === 0 && townField.text.trim().length > 2; opacity: 0.75; text: qsTr("No town by that name. Try another spelling, or the nearest larger town.") }
    ColumnLayout {
        visible: root.matches.length > 0
        spacing: 0
        Repeater {
            model: root.matches
            Button {
                id: match
                required property int index
                required property var modelData
                objectName: "townMatch." + index
                flat: true
                Material.roundedScale: theme.radius
                contentItem: Label { textFormat: Text.PlainText; text: match.modelData.name; verticalAlignment: Text.AlignVCenter }
                onClicked: root.choose(modelData)
            }
        }
    }
    Text_ { objectName: "personProblem"; visible: root.problem !== ""; color: theme.colors.red || theme.foreground; text: root.problems[root.problem] || "" }
    RowLayout {
        spacing: 12
        Button {
            id: saveButton
            objectName: "savePerson"
            text: qsTr("Show the chart")
            highlighted: true
            Material.roundedScale: theme.radius
            onClicked: root.submit()
            contentItem: Label { text: saveButton.text; color: theme.accentForeground; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
        }
        Button { text: qsTr("Cancel"); flat: true; Material.roundedScale: theme.radius; onClicked: root.cancelled() }
    }
}
