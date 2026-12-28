import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material

// A few options side by side, one of them chosen.
Row {
    id: root

    // [{ value, label }], and a font family for the label if it has its own
    property var options: []
    property var value
    signal chosen(var value)

    spacing: 6

    Repeater {
        model: root.options
        Button {
            id: option
            required property var modelData
            readonly property bool current: modelData.value === root.value
            objectName: root.objectName + "." + modelData.value
            text: modelData.label
            flat: !current
            highlighted: current
            Material.roundedScale: theme.radius
            Accessible.role: Accessible.RadioButton
            Accessible.checked: current
            onClicked: if (!current) root.chosen(modelData.value)
            contentItem: Label {
                text: option.text
                font.family: option.modelData.family || option.font.family
                font.pixelSize: option.font.pixelSize
                color: option.current && option.enabled ? theme.accentForeground : theme.foreground
                opacity: option.enabled ? 1 : 0.5
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
            }
        }
    }
}
