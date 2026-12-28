import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// Why a page can't change anything yet: its plugin is missing, off the bar, or
// too old for some of the settings. Hidden when all is well.
Rectangle {
    id: root

    required property string plugin
    required property string pluginName
    property var needs: []

    readonly property var about: backend.plugins[plugin]
    readonly property bool old: needs.some(key => about.supports.indexOf(key) === -1)

    visible: !about.installed || !about.onBar || old
    Layout.fillWidth: true
    implicitHeight: row.implicitHeight + 24
    radius: theme.radius
    color: "transparent"
    border.color: theme.accent

    RowLayout {
        id: row
        anchors.fill: parent
        anchors.margins: 12
        spacing: 16
        Label {
            objectName: root.plugin + "Notice"
            Layout.fillWidth: true
            wrapMode: Text.Wrap
            horizontalAlignment: Text.AlignLeft
            text: !root.about.installed ? qsTr("The %1 plugin isn't installed.").arg(root.pluginName)
                : !root.about.onBar ? qsTr("%1 isn't on the bar. Put it there to change its settings.").arg(root.pluginName)
                : qsTr("The installed %1 plugin is too old for some of these settings. Update it to use them.").arg(root.pluginName)
        }
        Button {
            visible: root.about.installed && !root.about.onBar
            text: qsTr("Put on the bar")
            Material.roundedScale: theme.radius
            onClicked: backend.putOnBar(root.plugin)
        }
    }
}
