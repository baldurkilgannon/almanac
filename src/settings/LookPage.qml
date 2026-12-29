import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// What is shown, and the style, colors and fonts of this window. The desktop keeps its own.
Flickable {
    id: root

    readonly property bool typing: hex.activeFocus
    property string role: "accent"
    readonly property color current: role === "accent" ? theme.accent : role === "background" ? theme.background : theme.foreground
    readonly property bool changed: look.theme !== "" || Object.keys(look.own).length > 0
        || look.titleFont !== look.titleFonts[0] || look.textFont !== look.textFonts[0]
        || look.style !== "pixel" || look.pictures !== "" || look.zoom !== 1
    readonly property var fontNames: ({ "monospace": qsTr("Desktop's font"), "IM FELL English": "Fell English", "Atkinson Hyperlegible": "Atkinson Hyperlegible" })

    readonly property var kinds: [
        { label: qsTr("Pixel"), fonts: ["Manaspace", "Pixelify Sans", "VT323", "Departure Mono"] },
        { label: qsTr("Old print"), fonts: ["IM FELL English", "EB Garamond", "Literata"] },
        { label: qsTr("Clean"), fonts: ["Inter", "Nunito"] },
        { label: qsTr("Easy to read"), fonts: ["Atkinson Hyperlegible", "Lexend"] },
        { label: qsTr("Desktop"), fonts: ["monospace"] }
    ]
    function kind(family) { return kinds.find(k => k.fonts.includes(family)).label }
    // By kind, starting with the one that goes with the title.
    function fonts(families, first) {
        const list = families.map(f => ({ value: f, label: fontNames[f] || f, family: f, group: kind(f) }))
        return list.filter(f => f.group === first).concat(list.filter(f => f.group !== first))
    }

    onVisibleChanged: if (visible) look.refresh()
    contentHeight: column.implicitHeight + 56
    boundsBehavior: Flickable.StopAtBounds
    ScrollBar.vertical: ScrollBar {}

    component Text_: Label {
        Layout.fillWidth: true
        horizontalAlignment: Text.AlignLeft
        wrapMode: Text.Wrap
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
                Title { Layout.fillWidth: true; text: qsTr("Settings") }
                Text_ { opacity: 0.75; text: qsTr("Only this window changes. Your desktop stays as it is.") }
            }
            PixelButton {
                objectName: "setupAgain"
                text: qsTr("Run the setup again")
                flat: true
                onClicked: look.started = false
            }
            PixelButton {
                objectName: "resetLook"
                text: qsTr("Reset the look")
                enabled: root.changed
                onClicked: look.reset()
            }
        }

        Title { text: qsTr("What to show"); small: true }
        Contents { Layout.fillWidth: true }

        // With the bar's horoscope these are on its page.
        Setting {
            objectName: "ownWheel"
            visible: look.astrology && !backend.omarchy
            name: qsTr("Wheel colors")
            about: qsTr("By element gives fire, earth, air and water signs a color each")
            Choice {
                objectName: "ownWheelColors"
                options: [{ value: "plain", label: qsTr("Plain") }, { value: "elements", label: qsTr("By element") }]
                value: backend.plugins.horoscope.settings.wheelColors || "plain"
                onChosen: value => backend.set("horoscope", "wheelColors", value)
            }
        }
        Setting {
            visible: look.astrology && !backend.omarchy
            name: qsTr("Lines between planets")
            about: qsTr("Which planets help each other and which pull apart")
            PixelSwitch {
                checked: backend.plugins.horoscope.settings.lines !== false
                onToggled: {
                    backend.set("horoscope", "lines", checked)
                    checked = Qt.binding(() => backend.plugins.horoscope.settings.lines !== false)
                }
            }
        }

        Title { text: qsTr("Style"); small: true }
        StylePicker { Layout.fillWidth: true }
        RowLayout {
            spacing: 14
            Label { text: qsTr("Pictures"); opacity: 0.75 }
            Choice {
                objectName: "pictures"
                options: [{ value: "", label: qsTr("Go with the style") }, { value: "pixel", label: qsTr("Pixel") }, { value: "line", label: qsTr("Lines") }]
                value: look.pictures
                onChosen: value => look.pictures = value
            }
        }

        Title { text: qsTr("Colors"); small: true }
        ThemePicker { Layout.fillWidth: true }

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
                    PixelField {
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
                    PixelButton {
                        objectName: "clearColor"
                        text: qsTr("Use the theme's")
                        enabled: look.own[root.role] !== undefined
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
        GridLayout {
            columns: column.width < 800 ? 1 : 3
            columnSpacing: 16
            rowSpacing: 8
            ColumnLayout {
                spacing: 6
                Label { text: qsTr("Titles"); opacity: 0.75 }
                PixelSelect {
                    objectName: "titleFont"
                    options: root.fonts(look.titleFonts, "")
                    value: look.titleFont
                    onChosen: value => look.titleFont = value
                }
            }
            ColumnLayout {
                spacing: 6
                Label { text: qsTr("Text"); opacity: 0.75 }
                PixelSelect {
                    objectName: "textFont"
                    options: root.fonts(look.textFonts, root.kind(look.titleFont))
                    value: look.textFont
                    onChosen: value => look.textFont = value
                }
            }
            PixelButton {
                objectName: "matchFont"
                Layout.alignment: Qt.AlignBottom
                Layout.bottomMargin: 4
                enabled: look.textFont !== look.match(look.titleFont)
                text: qsTr("Match the title")
                onClicked: look.textFont = look.match(look.titleFont)
            }
        }

        Title { text: qsTr("Size"); small: true }
        Choice {
            objectName: "zoom"
            options: [{ value: 1, label: qsTr("Normal") }, { value: 1.2, label: qsTr("Large") }, { value: 1.4, label: qsTr("Larger") }]
            value: look.zoom
            onChosen: value => look.zoom = value
        }
    }
}
