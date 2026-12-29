import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material

// The styles to draw the window in, each shown as itself.
Flow {
    spacing: 10
    Repeater {
        model: [{ key: "pixel", name: qsTr("Pixel"), font: "Manaspace" }, { key: "plain", name: qsTr("Plain"), font: "Inter" },
                { key: "paper", name: qsTr("Paper"), font: "IM FELL English" }, { key: "soft", name: qsTr("Soft"), font: "Nunito" },
                { key: "desktop", name: qsTr("Same as desktop"), font: "monospace" }]
        Panel {
            id: sample
            required property var modelData
            objectName: "style." + modelData.key
            style: modelData.key
            width: 196
            height: 104
            edge: look.style === modelData.key ? theme.accent : sampleHover.hovered ? theme.foreground : Qt.alpha(theme.foreground, 0.28)
            Accessible.role: Accessible.RadioButton
            Accessible.name: modelData.name
            Accessible.checked: look.style === modelData.key
            Label {
                x: 14
                y: 14
                width: parent.width - 28
                text: sample.modelData.name
                font.family: sample.modelData.font
                font.pixelSize: 18
                elide: Text.ElideRight
                fontSizeMode: Text.HorizontalFit
                minimumPixelSize: 9
            }
            Row {
                x: 14
                y: 54
                spacing: 10
                Panel {
                    style: sample.style
                    width: 76
                    height: 34
                    color: theme.accent
                    glow: Qt.darker(theme.accent, 1.08)
                    edge: Qt.darker(theme.accent, 1.3)
                    reach: 0.3
                    Label { anchors.centerIn: parent; text: "Aa"; color: theme.accentForeground; font.family: sample.modelData.font }
                }
                PixelIcon { width: 32; height: 32; picture: "weather_partly"; lines: sample.modelData.key !== "pixel" }
            }
            HoverHandler { id: sampleHover; cursorShape: Qt.PointingHandCursor }
            TapHandler { onTapped: look.style = sample.modelData.key }
        }
    }
}
