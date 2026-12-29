import QtQuick
import QtQuick.Layouts

// Twelve hours from the one the town's clock is in.
ColumnLayout {
    id: root

    readonly property real hour: weather.updated ? weather.townHour(win.minute) : 0
    readonly property var next: weather.hours.filter(h => h.time >= hour).slice(0, 12)

    visible: next.length > 1
    spacing: 12

    Title { text: qsTr("Next 12 hours"); small: true }
    HourStrip {
        objectName: "nextHours"
        Layout.fillWidth: true
        hours: root.next
        fromNow: root.next.length > 0 && root.next[0].time === root.hour
    }
}
