import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material

// A button in the app's style: a carved box, brighter under the pointer.
Button {
    id: root

    Material.elevation: 0
    background: Panel {
        implicitWidth: 60
        implicitHeight: 36
        readonly property bool lively: root.enabled && (root.hovered || root.visualFocus)
        color: root.highlighted ? theme.accent : root.down ? Qt.darker(theme.colors.selection, 1.15) : lively ? theme.colors.selection : root.flat ? "transparent" : theme.colors.lighter_background || theme.background
        glow: root.highlighted ? Qt.darker(theme.accent, 1.08) : color.a === 0 ? Qt.alpha(theme.colors.selection, 0.22) : Qt.tint(color, Qt.alpha(theme.accent, 0.1))
        edge: root.highlighted ? Qt.darker(theme.accent, 1.3) : lively ? theme.accent : Qt.alpha(theme.foreground, root.enabled ? 0.28 : 0.14)
        reach: root.enabled ? 0.15 : 0
        density: 0.25
    }
}
