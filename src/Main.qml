import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

ApplicationWindow {
    id: win
    width: 1060
    height: 760
    minimumWidth: 800
    minimumHeight: 460
    visible: true
    title: "Almanac"
    color: theme.background
    font.family: "Departure Mono"

    Material.theme: theme.light ? Material.Light : Material.Dark
    Material.accent: theme.accent
    Material.background: theme.background
    Material.foreground: theme.foreground

    readonly property bool rightToLeft: Qt.application.layoutDirection === Qt.RightToLeft

    property int page: 0
    readonly property var pages: [
        { key: "almanac", label: qsTr("Today") },
        { key: "garden", label: qsTr("Garden") },
        { key: "tarot", label: qsTr("Tarot") },
        { key: "horoscope", label: qsTr("Horoscope") },
        { key: "moon", label: qsTr("Moon") }
    ]
    readonly property bool onToday: page === 0 && !help.opened
    readonly property bool onTarot: page === 2 && !help.opened

    Shortcut { sequence: "?"; enabled: !garden.typing; onActivated: help.opened ? help.close() : help.open() }
    Shortcut { sequence: "Q"; enabled: !garden.typing; onActivated: Qt.quit() }
    Shortcut { sequence: "1"; enabled: !garden.typing; onActivated: win.page = 0 }
    Shortcut { sequence: "2"; enabled: !garden.typing; onActivated: win.page = 1 }
    Shortcut { sequence: "3"; enabled: !garden.typing; onActivated: win.page = 2 }
    Shortcut { sequence: "4"; enabled: !garden.typing; onActivated: win.page = 3 }
    Shortcut { sequence: "5"; enabled: !garden.typing; onActivated: win.page = 4 }
    Shortcut { sequence: "Left"; enabled: win.onToday; onActivated: almanac.step(-1) }
    Shortcut { sequence: "Right"; enabled: win.onToday; onActivated: almanac.step(1) }
    Shortcut { sequence: "Up"; enabled: win.onTarot; onActivated: tarot.pick(-1) }
    Shortcut { sequence: "Down"; enabled: win.onTarot; onActivated: tarot.pick(1) }
    Shortcut { sequence: "U"; enabled: win.onTarot; onActivated: tarot.use() }
    Shortcut { sequence: "L"; enabled: win.onTarot && !!tarot.deck; onActivated: tarot.large = tarot.large < 0 ? 0 : -1 }
    Shortcut { sequence: "Left"; enabled: win.onTarot && tarot.large >= 0; onActivated: tarot.step(win.rightToLeft ? 1 : -1) }
    Shortcut { sequence: "Right"; enabled: win.onTarot && tarot.large >= 0; onActivated: tarot.step(win.rightToLeft ? -1 : 1) }
    Shortcut { sequence: "Escape"; enabled: win.onTarot && tarot.large >= 0; onActivated: tarot.large = -1 }

    // Right-to-left languages mirror the window; the Translator sets the
    // application's layout direction.
    Item {
        anchors.fill: parent
        LayoutMirroring.enabled: win.rightToLeft
        LayoutMirroring.childrenInherit: true

        RowLayout {
            anchors.fill: parent
            spacing: 0

            Rectangle {
                Layout.preferredWidth: 180
                Layout.fillHeight: true
                color: theme.colors.lighter_background || theme.background

                Column {
                    anchors.fill: parent
                    anchors.margins: 8
                    spacing: 2
                    Repeater {
                        model: win.pages
                        delegate: Rectangle {
                            id: tab
                            required property int index
                            required property var modelData
                            objectName: "page." + modelData.key
                            width: parent.width
                            height: 44
                            radius: Math.min(4, theme.radius)
                            color: win.page === index ? theme.colors.selection : "transparent"
                            Label {
                                anchors.fill: parent
                                anchors.leftMargin: 12
                                anchors.rightMargin: 12
                                verticalAlignment: Text.AlignVCenter
                                text: tab.modelData.label
                                font.pixelSize: 15
                                elide: Text.ElideRight
                            }
                            MouseArea { anchors.fill: parent; onClicked: win.page = tab.index }
                        }
                    }
                }
                Label {
                    anchors.left: parent.left
                    anchors.bottom: parent.bottom
                    anchors.margins: 20
                    text: qsTr("? for shortcuts")
                    font.pixelSize: 12
                    opacity: 0.6
                }
            }

            ColumnLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                spacing: 0

                StackLayout {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    currentIndex: win.page
                    AlmanacPage { id: almanac }
                    GardenPage { id: garden; now: almanac.now }
                    TarotPage { id: tarot }
                    HoroscopePage {}
                    MoonPage {}
                }

                Rectangle {
                    visible: backend.problem !== ""
                    Layout.fillWidth: true
                    implicitHeight: problemRow.implicitHeight + 16
                    color: theme.colors.lighter_background || theme.background
                    RowLayout {
                        id: problemRow
                        anchors.fill: parent
                        anchors.leftMargin: 28
                        anchors.rightMargin: 12
                        Label {
                            objectName: "problem"
                            Layout.fillWidth: true
                            textFormat: Text.PlainText
                            wrapMode: Text.Wrap
                            text: qsTr("That didn't work: %1").arg(backend.problem)
                            color: theme.colors.red || theme.foreground
                        }
                        Button {
                            text: qsTr("Dismiss")
                            flat: true
                            Material.roundedScale: theme.radius
                            onClicked: backend.dismissProblem()
                        }
                    }
                }
            }
        }
    }

    Popup {
        id: help
        objectName: "help"
        anchors.centerIn: Overlay.overlay
        modal: true
        focus: true
        padding: 24
        background: Rectangle {
            color: theme.background
            border.color: theme.colors.selection
            radius: theme.radius
        }

        ColumnLayout {
            spacing: 8
            // A popup is not an Item and doesn't inherit the window's
            // mirroring, so its content opts in.
            LayoutMirroring.enabled: win.rightToLeft
            LayoutMirroring.childrenInherit: true

            Repeater {
                model: [
                    { keys: "1 2 3 4 5", action: qsTr("Today, Garden, Tarot, Horoscope, Moon") },
                    { keys: "↑ ↓", action: qsTr("Look at another deck") },
                    { keys: "U", action: qsTr("Use the deck") },
                    { keys: "L", action: qsTr("See the cards large, or go back") },
                    { keys: "← →", action: qsTr("Go round the year, or through the large cards") },
                    { keys: "?", action: qsTr("Show or hide the shortcuts") },
                    { keys: "Q", action: qsTr("Quit") }
                ]
                delegate: RowLayout {
                    required property var modelData
                    spacing: 24

                    Label {
                        Layout.preferredWidth: 96
                        text: modelData.keys
                        color: theme.accent
                        font.bold: true
                    }
                    Label { text: modelData.action }
                }
            }
        }
    }
}
