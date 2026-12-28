import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// The colors and fonts of this window. The desktop keeps its own.
Flickable {
    id: root

    readonly property bool typing: hex.activeFocus
    property string role: "accent"
    readonly property color current: role === "accent" ? theme.accent : role === "background" ? theme.background : theme.foreground
    readonly property bool changed: look.theme !== "" || Object.keys(look.own).length > 0
        || look.titleFont !== look.titleFonts[0] || look.textFont !== look.textFonts[0]
    readonly property var fontNames: ({ "monospace": qsTr("Desktop's font"), "IM FELL English": "Fell English", "Atkinson Hyperlegible": "Atkinson" })

    function fonts(families) { return families.map(f => ({ value: f, label: fontNames[f] || f, family: f })) }

    onVisibleChanged: if (visible) look.refresh()
    contentHeight: column.implicitHeight + 56
    boundsBehavior: Flickable.StopAtBounds
    ScrollBar.vertical: ScrollBar {}

    component Text_: Label {
        Layout.fillWidth: true
        horizontalAlignment: Text.AlignLeft
        wrapMode: Text.Wrap
    }
    component Swatch: Rectangle {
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
        radius: Math.min(4, theme.radius)
        color: paper
        border.width: on ? 3 : 1
        border.color: on ? theme.accent : hover.hovered ? theme.foreground : Qt.alpha(theme.foreground, 0.25)
        Label {
            x: 12
            y: 10
            width: parent.width - 24
            text: swatch.name
            color: swatch.ink
            elide: Text.ElideRight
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

    ColumnLayout {
        id: column
        x: 28
        y: 28
        width: root.width - 56
        spacing: 20

        RowLayout {
            Layout.fillWidth: true
            spacing: 16
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 6
                Title { Layout.fillWidth: true; text: qsTr("Look") }
                Text_ { opacity: 0.75; text: qsTr("Only this window changes. Your desktop keeps its theme.") }
            }
            Button {
                objectName: "resetLook"
                text: qsTr("Reset everything")
                enabled: root.changed
                Material.roundedScale: theme.radius
                onClicked: look.reset()
            }
        }

        Title { text: qsTr("Theme"); small: true }
        Flow {
            Layout.fillWidth: true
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

        Title { text: qsTr("Your own colors"); small: true }
        GridLayout {
            Layout.fillWidth: true
            // Below each other in a narrow window.
            columns: column.width < 680 ? 1 : 2
            columnSpacing: 32
            rowSpacing: 20
            ColorWheel {
                objectName: "colorWheel"
                value: root.current
                onPicked: value => look.setColor(root.role, value)
            }
            ColumnLayout {
                Layout.fillWidth: true
                Layout.alignment: Qt.AlignTop
                spacing: 14
                Choice {
                    objectName: "role"
                    options: [{ value: "accent", label: qsTr("Accent") }, { value: "background", label: qsTr("Background") }, { value: "foreground", label: qsTr("Text") }]
                    value: root.role
                    onChosen: value => root.role = value
                }
                RowLayout {
                    spacing: 12
                    Rectangle {
                        Layout.preferredWidth: 44
                        Layout.preferredHeight: 44
                        color: root.current
                        border.color: Qt.alpha(theme.foreground, 0.3)
                    }
                    TextField {
                        id: hex
                        objectName: "hex"
                        Layout.preferredWidth: 130
                        maximumLength: 7
                        font.family: win.font.family
                        Accessible.name: qsTr("Color code")
                        validator: RegularExpressionValidator { regularExpression: /#?[0-9a-fA-F]{6}/ }
                        // Follows the wheel, except while a code is being typed.
                        Binding on text { value: String(root.current); when: !hex.activeFocus; restoreMode: Binding.RestoreNone }
                        onAccepted: {
                            look.setColor(root.role, text[0] === "#" ? text : "#" + text)
                            focus = false
                        }
                        Keys.onEscapePressed: focus = false
                    }
                    Button {
                        objectName: "clearColor"
                        text: qsTr("Use the theme's")
                        enabled: look.own[root.role] !== undefined
                        Material.roundedScale: theme.radius
                        onClicked: look.clearColor(root.role)
                    }
                }
                Text_ {
                    objectName: "faint"
                    visible: theme.contrast < 4.5
                    color: theme.contrast < 2 ? (theme.light ? "black" : "white") : theme.foreground
                    text: qsTr("The text is hard to read on this background. Pick a lighter or darker color for one of them.")
                }
            }
        }

        Title { text: qsTr("Fonts"); small: true }
        ColumnLayout {
            Layout.fillWidth: true
            spacing: 8
            Label { text: qsTr("Titles"); opacity: 0.75 }
            Choice {
                objectName: "titleFont"
                options: root.fonts(look.titleFonts)
                value: look.titleFont
                onChosen: value => look.titleFont = value
            }
        }
        ColumnLayout {
            Layout.fillWidth: true
            spacing: 8
            Label { text: qsTr("Text"); opacity: 0.75 }
            Choice {
                objectName: "textFont"
                options: root.fonts(look.textFonts)
                value: look.textFont
                onChosen: value => look.textFont = value
            }
        }
    }
}
