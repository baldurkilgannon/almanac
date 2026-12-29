import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// Which pages and words there are, and how the year is told.
ColumnLayout {
    spacing: 20

    component Text_: Label {
        Layout.fillWidth: true
        horizontalAlignment: Text.AlignLeft
        wrapMode: Text.Wrap
    }

    GridLayout {
        columns: 2
        columnSpacing: 24
        rowSpacing: 0
        PixelSwitch {
            objectName: "showTarot"
            text: qsTr("Tarot")
            checked: look.tarot
            onToggled: look.tarot = checked
        }
        PixelSwitch {
            objectName: "showFishing"
            text: qsTr("Fishing")
            checked: look.fishing
            onToggled: look.fishing = checked
        }
        PixelSwitch {
            objectName: "showAstrology"
            text: qsTr("Astrology: horoscope, birth charts and zodiac signs")
            checked: look.astrology
            onToggled: look.astrology = checked
        }
        PixelSwitch {
            objectName: "showHunting"
            text: qsTr("Hunting")
            checked: look.hunting
            onToggled: look.hunting = checked
        }
    }
    Text_ { opacity: 0.65; text: qsTr("Turning one off hides it here. Nothing is deleted.") + (backend.omarchy ? " " + qsTr("The desktop's bar doesn't change.") : "") }

    Setting {
        name: qsTr("The year")
        about: qsTr("Holidays on a month calendar, the wheel of the year with its old festivals, or both")
        Choice {
            objectName: "year"
            options: [{ value: "calendar", label: qsTr("Calendar") }, { value: "wheel", label: qsTr("Wheel") }, { value: "both", label: qsTr("Both") }]
            value: look.year
            onChosen: value => look.year = value
        }
    }
}
