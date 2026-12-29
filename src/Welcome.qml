import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// The first start: how it looks, where you are, what to show and what may be looked up.
// Every answer is kept as it is given, by the same controls the pages have.
Rectangle {
    id: root

    property int step: 0
    readonly property bool typing: !!body.item && !!body.item.typing
    readonly property var steps: [
        { title: qsTr("Welcome to Almanac"), about: qsTr("The day, the garden, the weather and the sky in one window. Pick a look to start with. You can change everything here later."), part: looks },
        { title: qsTr("Where are you?"), about: qsTr("Your town gives you its weather, sunrise, frost dates and what grows there. You can also leave it out and pick one later."), part: town },
        { title: qsTr("What would you like to see?"), about: "", part: contents },
        { title: qsTr("What may Almanac look up?"), about: qsTr("Almanac is free and collects nothing about you. These ask other services for more, and stay off unless you turn them on."), part: extras }
    ]
    readonly property bool last: step === steps.length - 1
    function next() { if (last) look.started = true; else ++step }

    color: theme.background
    onStepChanged: scroll.contentY = 0

    component Text_: Label {
        Layout.fillWidth: true
        horizontalAlignment: Text.AlignLeft
        wrapMode: Text.Wrap
    }
    // Something asked of a service, and what that service gets to know.
    component Extra: ColumnLayout {
        id: extra
        property alias name: onOff.objectName
        property alias text: onOff.text
        property alias checked: onOff.checked
        property string about
        signal toggled(bool on)
        Layout.fillWidth: true
        spacing: 2
        PixelSwitch { id: onOff; onToggled: extra.toggled(checked) }
        Text_ { Layout.leftMargin: 62; opacity: 0.75; text: extra.about }
    }

    Shortcut { sequence: "Return"; enabled: !root.typing; onActivated: root.next() }
    Shortcut { sequence: "Enter"; enabled: !root.typing; onActivated: root.next() }

    Component {
        id: looks
        ColumnLayout {
            spacing: 20
            Title { text: qsTr("Style"); small: true }
            StylePicker { Layout.fillWidth: true }
            Title { text: qsTr("Size"); small: true }
            Choice {
                objectName: "zoom"
                options: [{ value: 1, label: qsTr("Normal") }, { value: 1.2, label: qsTr("Large") }, { value: 1.4, label: qsTr("Larger") }]
                value: look.zoom
                onChosen: value => look.zoom = value
            }
            Title { text: qsTr("Colors"); small: true }
            ThemePicker { Layout.fillWidth: true }
        }
    }
    Component {
        id: town
        ColumnLayout {
            readonly property bool typing: picker.typing
            spacing: 20
            Title {
                objectName: "chosenTown"
                visible: !!weather.place.name
                small: true
                textFormat: Text.PlainText
                text: [weather.place.name, weather.place.region].filter(s => !!s).join(", ")
            }
            TownPicker {
                id: picker
                Layout.fillWidth: true
                // The Moon is the other way up south of the equator. On Omarchy that is the bar's to say.
                onPicked: place => { if (!backend.omarchy) backend.set("moon", "hemisphere", place.latitude < 0 ? "south" : "north") }
            }
            Choice {
                objectName: "units"
                options: [{ value: false, label: "°C" }, { value: true, label: "°F" }]
                value: weather.imperial
                onChosen: value => weather.imperial = value
            }
        }
    }
    Component { id: contents; Contents {} }
    Component {
        id: extras
        ColumnLayout {
            spacing: 18
            Extra {
                name: "enableRadar"
                text: qsTr("Rain radar from RainViewer")
                about: qsTr("Asks for the radar pictures of the part of the map you look at, at first round your town.")
                checked: weather.radar.enabled
                onToggled: on => weather.radar.enabled = on
            }
            Extra {
                name: "animalsNear"
                text: qsTr("Animals seen near you, from iNaturalist")
                about: qsTr("Sends your town's position, rounded to about ten kilometres, once a month.")
                checked: wildlife.on
                onToggled: on => wildlife.on = on
            }
            Extra {
                name: "tidesNear"
                text: qsTr("Tides")
                about: qsTr("In the US this asks NOAA for the nearest tide station's times; only the station's number is sent. Elsewhere it sends your town's rounded position to Open-Meteo.")
                checked: tides.on
                onToggled: on => tides.on = on
            }
            Extra {
                name: "alwaysPictures"
                text: qsTr("Pictures of animals and plants, from Wikipedia")
                about: qsTr("Sends the name of the animal or plant when you open it.")
                checked: look.alwaysPictures
                onToggled: on => look.alwaysPictures = on
            }
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.topMargin: 28
        anchors.bottomMargin: 20
        spacing: 16

        ColumnLayout {
            Layout.fillWidth: false
            Layout.preferredWidth: scroll.wide
            Layout.alignment: Qt.AlignHCenter
            spacing: 8
            Title { objectName: "setupTitle"; Layout.fillWidth: true; text: root.steps[root.step].title }
            Text_ { visible: text !== ""; opacity: 0.75; text: root.steps[root.step].about }
        }
        Flickable {
            id: scroll
            readonly property real wide: Math.min(824, root.width - 56)
            Layout.fillWidth: true
            Layout.fillHeight: true
            contentHeight: body.height
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.vertical: ScrollBar { policy: scroll.contentHeight > scroll.height ? ScrollBar.AlwaysOn : ScrollBar.AsNeeded }
            Loader {
                id: body
                x: (scroll.width - width) / 2
                width: scroll.wide
                sourceComponent: root.steps[root.step].part
            }
        }
        RowLayout {
            Layout.fillWidth: false
            Layout.preferredWidth: scroll.wide
            Layout.alignment: Qt.AlignHCenter
            spacing: 12
            PixelButton { objectName: "setupSkip"; visible: !root.last; flat: true; text: qsTr("Skip the setup"); onClicked: look.started = true }
            Item { Layout.fillWidth: true }
            Label { opacity: 0.65; text: qsTr("%1 of %2").arg(root.step + 1).arg(root.steps.length) }
            PixelButton { objectName: "setupBack"; enabled: root.step > 0; flat: true; text: qsTr("Back"); onClicked: --root.step }
            PixelButton { objectName: "setupNext"; highlighted: true; text: root.last ? qsTr("Open Almanac") : qsTr("Next"); onClicked: root.next() }
        }
    }
}
