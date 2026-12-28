import QtQuick
import QtQuick.Controls

Slider {
    id: root

    implicitHeight: 32
    background: Panel {
        x: root.leftPadding
        y: root.topPadding + (root.availableHeight - height) / 2
        width: root.availableWidth
        height: 10
        notch: 1
        edge: Qt.alpha(theme.foreground, 0.28)
        Panel {
            width: root.visualPosition * parent.width
            height: parent.height
            notch: 1
            color: theme.accent
            glow: Qt.darker(theme.accent, 1.12)
            reach: 1
        }
    }
    handle: Panel {
        x: root.leftPadding + root.visualPosition * (root.availableWidth - width)
        y: root.topPadding + (root.availableHeight - height) / 2
        width: 16
        height: 24
        color: theme.foreground
        glow: Qt.tint(theme.foreground, Qt.alpha(theme.accent, 0.4))
        edge: root.pressed || root.hovered || root.visualFocus ? theme.accent : Qt.darker(theme.foreground, 1.5)
        reach: 0.8
    }
}
