import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material

// The color themes, each in its own colors.
Flow {
    component Swatch: Panel {
        id: swatch
        property string slug
        property string name
        property color accent
        property color paper
        property color ink
        readonly property bool on: look.theme === slug
        objectName: "theme." + (slug || "desktop")
        width: 196
        height: 62
        color: paper
        edge: on ? theme.accent : hover.hovered ? theme.foreground : Qt.alpha(theme.foreground, 0.25)
        Label {
            x: 12
            y: 10
            width: parent.width - 24
            text: swatch.name
            color: swatch.ink
            elide: Text.ElideRight
            fontSizeMode: Text.HorizontalFit
            minimumPixelSize: 9
        }
        Row {
            x: 12
            y: 38
            spacing: 4
            Rectangle { width: 44; height: 10; color: swatch.accent }
            Rectangle { width: 22; height: 10; color: swatch.ink }
        }
        HoverHandler { id: hover; cursorShape: Qt.PointingHandCursor }
        TapHandler { onTapped: look.theme = swatch.slug }
    }

    spacing: 10
    Swatch {
        name: qsTr("Same as desktop")
        accent: theme.desktop.accent
        paper: theme.desktop.background
        ink: theme.desktop.foreground
    }
    Repeater {
        model: look.themes
        Swatch {
            required property var modelData
            slug: modelData.slug
            name: modelData.name
            accent: modelData.accent
            paper: modelData.background
            ink: modelData.foreground
        }
    }
}
