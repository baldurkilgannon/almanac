import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// One entry of the dictionary: what it is, and where to read more.
ColumnLayout {
    id: root

    property var entry: null
    // A line under the title, such as when it falls.
    property string note
    // Only http(s) to Wikipedia, whatever the entry says.
    readonly property string link: entry ? glossary.link(entry.wiki) : ""

    spacing: 12

    Label {
        Layout.fillWidth: true
        horizontalAlignment: Text.AlignLeft
        text: root.entry ? glossary.groupName(root.entry.group) : ""
        font.pixelSize: 12
        opacity: 0.65
    }
    RowLayout {
        Layout.fillWidth: true
        spacing: 14
        PixelIcon { visible: picture !== ""; Layout.preferredWidth: 64; Layout.preferredHeight: 64; picture: root.entry && root.entry.icon || "" }
        Title {
            objectName: "entryName"
            Layout.fillWidth: true
            textFormat: Text.PlainText
            text: root.entry ? root.entry.name : ""
        }
    }
    Label {
        visible: root.note !== ""
        Layout.fillWidth: true
        horizontalAlignment: Text.AlignLeft
        wrapMode: Text.Wrap
        color: theme.accent
        text: root.note
    }
    Photo { Layout.fillWidth: true; entry: root.entry }
    Label {
        objectName: "entryText"
        Layout.fillWidth: true
        horizontalAlignment: Text.AlignLeft
        wrapMode: Text.Wrap
        lineHeight: 1.3
        textFormat: Text.PlainText
        text: root.entry ? root.entry.text : ""
    }
    PixelButton {
        objectName: "wikipedia"
        text: qsTr("Read more on Wikipedia")
        onClicked: Qt.openUrlExternally(root.link)
        ToolTip.visible: hovered
        ToolTip.delay: 600
        ToolTip.text: root.link
    }
}
