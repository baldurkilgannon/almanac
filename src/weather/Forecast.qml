import QtQuick
import QtQuick.Layouts

// The next hours and the week, for Today.
ColumnLayout {
    spacing: 12

    NextHours { Layout.fillWidth: true; Layout.maximumWidth: 820 }
    Title { text: qsTr("The week"); small: true }
    DayStrip { Layout.fillWidth: true; Layout.maximumWidth: 820; days: weather.days.slice(0, 7) }
}
