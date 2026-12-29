import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// One setting: what it is on one side, its control on the other.
RowLayout {
    id: root

    property string name
    property string about
    default property alias control: slot.data

    Layout.fillWidth: true
    spacing: 24

    ColumnLayout {
        Layout.fillWidth: true
        spacing: 2
        Label { Layout.fillWidth: true; text: root.name; font.pixelSize: 15; wrapMode: Text.Wrap; horizontalAlignment: Text.AlignLeft }
        Label {
            Layout.fillWidth: true
            visible: text !== ""
            text: root.about
            opacity: 0.65
            wrapMode: Text.Wrap
            horizontalAlignment: Text.AlignLeft
        }
    }
    Item {
        id: slot
        Layout.preferredWidth: childrenRect.width
        Layout.preferredHeight: childrenRect.height
    }
}
