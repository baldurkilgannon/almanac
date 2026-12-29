import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "Outdoors.js" as Outdoors

// The user's own seasons, copied from the official rules, and where those are.
ColumnLayout {
    id: root

    required property bool fishing
    required property real today
    readonly property string day: new Date(today).toISOString().slice(0, 10)
    readonly property bool typing: name.activeFocus || from.activeFocus || to.activeFocus
    readonly property string agency: Outdoors.agency(weather.place, fishing)
    readonly property var list: outdoors.seasons.map((s, i) => Object.assign({ nth: i }, s)).filter(s => s.fishing === fishing)
    spacing: 12

    function date(iso) { return translator.language ? weather.dayName(Date.parse(iso + "T00:00:00Z"), "d MMM yyyy") : "" }
    component Text_: Label {
        Layout.fillWidth: true
        horizontalAlignment: Text.AlignLeft
        wrapMode: Text.Wrap
    }

    Title { text: qsTr("Seasons"); small: true }
    Text_ {
        text: qsTr("Dates and limits depend on the place, the species and the year, and no service lists them all, so Almanac doesn't guess. Copy yours from the official rules.")
    }
    PixelButton {
        objectName: "agency"
        visible: root.agency !== ""
        text: root.agency ? qsTr("Official rules for %1").arg(String(weather.place.region).split(",")[0]) : ""
        onClicked: Qt.openUrlExternally(root.agency)
    }
    Repeater {
        model: root.list
        RowLayout {
            id: season
            required property var modelData
            required property int index
            readonly property int opens: outdoors.days(root.day, modelData.from)
            readonly property int closes: outdoors.days(root.day, modelData.to)
            Layout.fillWidth: true
            Layout.maximumWidth: 820
            spacing: 16
            Text_ { textFormat: Text.PlainText; text: season.modelData.name }
            Label { opacity: 0.75; text: qsTr("%1 – %2").arg(root.date(season.modelData.from)).arg(root.date(season.modelData.to)) }
            Label {
                objectName: "season." + season.index
                Layout.preferredWidth: 170
                horizontalAlignment: Text.AlignLeft
                color: season.opens <= 0 && season.closes >= 0 ? theme.accent : theme.foreground
                text: season.closes < 0 ? qsTr("Closed") : season.opens > 0 ? qsTr("Opens in %n days", "", season.opens)
                    : season.closes === 0 ? qsTr("Last day") : qsTr("Open, %n days left", "", season.closes)
            }
            PixelButton { flat: true; text: qsTr("Remove"); onClicked: outdoors.remove(season.modelData.nth) }
        }
    }
    RowLayout {
        Layout.fillWidth: true
        Layout.maximumWidth: 820
        spacing: 8
        PixelField { id: name; objectName: "seasonName"; Layout.fillWidth: true; maximumLength: 60; placeholderText: root.fishing ? qsTr("Fish") : qsTr("Animal and method") }
        PixelField { id: from; objectName: "seasonFrom"; Layout.preferredWidth: 180; maximumLength: 10; placeholderText: qsTr("First day") }
        PixelField { id: to; objectName: "seasonTo"; Layout.preferredWidth: 180; maximumLength: 10; placeholderText: qsTr("Last day"); onAccepted: add.clicked() }
        PixelButton {
            id: add
            objectName: "addSeason"
            text: qsTr("Add")
            onClicked: {
                wrong.what = outdoors.add(name.text, from.text, to.text, root.fishing)
                if (wrong.what !== "") return
                for (const field of [name, from, to]) { field.clear(); field.focus = false }
            }
        }
    }
    Text_ { opacity: 0.6; font.pixelSize: 12; text: qsTr("Dates like %1.").arg("2027-04-01") }
    Text_ { id: wrong; property string what; objectName: "seasonWrong"; visible: what !== ""; color: theme.colors.red || theme.foreground; text: what === "wrong" ? qsTr("Enter a name and two dates, at most a year apart.") : what === "full" ? qsTr("There is room for 60 seasons. Remove an old one first.") : qsTr("It couldn't be saved.") }
}
