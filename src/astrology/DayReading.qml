import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "astro/Chart.mjs" as Chart

// The day's horoscope from the user's own birth chart, worked out as the horoscope
// plugin does: the house the Moon is in, and the closest contacts to the chart.
ColumnLayout {
    id: root

    required property real now
    // Only the headline and what it says first.
    property bool brief: false
    readonly property var you: charts.people.find(p => p.you && p.complete) || null
    readonly property var chart: you ? Chart.natal(you) : null
    readonly property var day: chart ? Chart.daily(chart, new Date(now).setHours(12, 0, 0, 0)) : null
    readonly property string house: day ? "house." + day.house + "." + day.variant + "." : ""
    readonly property bool reasons: !brief && backend.plugins.horoscope.settings.reasons !== false

    function say(key) { return charts.words[key] || "" }
    function reading(t) {
        const text = say("transit." + t.body + "." + t.tone).replace("%1", say("domain." + t.point))
        return text.charAt(0).toUpperCase() + text.slice(1)
    }
    function because(t) { return say("because").replace("%1", say("body." + t.body)).replace("%2", say("aspect." + t.name)).replace("%3", say("point." + t.point)) }

    spacing: brief ? 6 : 16

    component Part: ColumnLayout {
        property string text
        property string why
        Layout.fillWidth: true
        visible: text !== ""
        spacing: 4
        Label { Layout.fillWidth: true; horizontalAlignment: Text.AlignLeft; wrapMode: Text.Wrap; lineHeight: 1.25; textFormat: Text.PlainText; text: parent.text }
        Label { visible: root.reasons; Layout.fillWidth: true; horizontalAlignment: Text.AlignLeft; wrapMode: Text.Wrap; font.pixelSize: 12; opacity: 0.6; textFormat: Text.PlainText; text: parent.why }
    }

    ColumnLayout {
        Layout.fillWidth: true
        spacing: 6
        Label { font.pixelSize: 12; opacity: 0.65; text: qsTr("Horoscope for today") }
        Title {
            objectName: root.brief ? "dayReadingSmall" : "dayReading"
            Layout.fillWidth: true
            small: true
            textFormat: Text.PlainText
            text: root.day ? root.say(root.house + "head") : qsTr("Yours needs your birthday")
        }
    }
    Label {
        visible: !root.day
        Layout.fillWidth: true
        horizontalAlignment: Text.AlignLeft
        wrapMode: Text.Wrap
        opacity: 0.75
        text: qsTr("It is worked out on this computer and never leaves it. The time and town of your birth make it closer, if you know them.")
    }
    PixelButton { objectName: root.brief ? "addBirthSmall" : "addBirth"; visible: !root.day; text: qsTr("Add yourself"); onClicked: win.addYourself() }
    Part { text: root.day ? root.say(root.house + "text") : ""; why: root.day ? root.say("houseLine").replace("%1", root.say("ordinal." + root.day.house)) : "" }
    Part { visible: !root.brief && text !== ""; text: root.day && root.day.main ? root.reading(root.day.main) : ""; why: root.day && root.day.main ? root.because(root.day.main) : "" }
    Label { visible: !root.brief && !!root.day && !!root.day.background; font.pixelSize: 12; color: theme.accent; text: root.say("background") }
    Part { visible: !root.brief && text !== ""; text: root.day && root.day.background ? root.reading(root.day.background) : ""; why: root.day && root.day.background ? root.because(root.day.background) : "" }
    Label {
        visible: !root.brief && !!root.day
        Layout.fillWidth: true
        horizontalAlignment: Text.AlignLeft
        wrapMode: Text.Wrap
        opacity: 0.75
        text: root.day ? root.say("moonIn").replace("%1", glossary.entry("sign." + root.day.moonSign).name) + (root.day.mercuryRetrograde ? "  ·  " + root.say("mercury") : "") : ""
    }
    PixelButton { objectName: "openHoroscope"; visible: root.brief && !!root.day; flat: true; text: qsTr("The whole horoscope"); onClicked: win.go("horoscope") }
}
