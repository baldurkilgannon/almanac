import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material

// A line to type in, sunk into the page.
TextField {
    id: root

    Material.containerStyle: Material.Filled
    background: Panel {
        implicitWidth: 120
        implicitHeight: 48
        color: theme.light ? Qt.darker(theme.background, 1.04) : Qt.darker(theme.background, 1.25)
        edge: root.activeFocus ? theme.accent : Qt.alpha(theme.foreground, 0.28)
        density: 0
    }
}
