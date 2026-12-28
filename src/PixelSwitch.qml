import QtQuick
import QtQuick.Controls

Switch {
    id: root

    indicator: Panel {
        reach: 0.5
        implicitWidth: 48
        implicitHeight: 24
        x: root.text ? (root.mirrored ? root.width - width - root.rightPadding : root.leftPadding) : root.leftPadding + (root.availableWidth - width) / 2
        y: root.topPadding + (root.availableHeight - height) / 2
        opacity: root.enabled ? 1 : 0.5
        color: root.checked ? theme.accent : theme.colors.lighter_background || theme.background
        glow: root.checked ? Qt.darker(theme.accent, 1.1) : theme.colors.selection
        edge: root.visualFocus ? theme.foreground : Qt.alpha(theme.foreground, 0.35)
        Panel {
            x: root.visualPosition * (parent.width - width)
            width: 22
            height: 24
            color: theme.foreground
            glow: Qt.darker(theme.foreground, 1.12)
            edge: Qt.darker(theme.foreground, 1.5)
            Behavior on x { NumberAnimation { duration: 90 } }
        }
    }
}
