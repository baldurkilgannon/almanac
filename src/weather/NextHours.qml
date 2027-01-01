import QtQuick
import QtQuick.Layouts

// Twelve hours from the one the town's clock is in.
ColumnLayout {
    id: root

    property bool tv: false
    readonly property real hour: weather.updated ? weather.townHour(win.minute) : 0
    readonly property var next: weather.hours.filter(h => h.time >= hour).slice(0, 12)

    visible: next.length > 1
    spacing: tv ? 4 : 12

    Title { text: qsTr("Next 12 hours"); small: true }
    HourStrip {
        objectName: "nextHours"
        Layout.fillWidth: true
        tv: root.tv
        hours: root.next
        fromNow: root.next.length > 0 && root.next[0].time === root.hour
    }
}
