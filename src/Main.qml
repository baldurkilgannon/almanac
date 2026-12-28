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
    font.family: look.textFont

    Material.theme: theme.light ? Material.Light : Material.Dark
    Material.accent: theme.accent
    Material.background: theme.background
    Material.foreground: theme.foreground

    readonly property bool rightToLeft: Qt.application.layoutDirection === Qt.RightToLeft

    property int page: 0
    readonly property var pages: [
        { key: "almanac", label: qsTr("Today") },
        { key: "garden", label: qsTr("Garden") },
        { key: "animals", label: qsTr("Animals") },
        { key: "tarot", label: qsTr("Tarot") },
        { key: "charts", label: qsTr("Charts") },
        { key: "horoscope", label: qsTr("Horoscope") },
        { key: "moon", label: qsTr("Moon") },
        { key: "sky", label: qsTr("Night sky") },
        { key: "dictionary", label: qsTr("Dictionary") },
        { key: "look", label: qsTr("Look") }
    ]
    readonly property bool clear: !help.opened && !info.opened
    readonly property bool onToday: pages[page].key === "almanac" && clear
    readonly property bool onTarot: pages[page].key === "tarot" && clear
    readonly property bool onDictionary: pages[page].key === "dictionary" && clear
    readonly property bool onCharts: pages[page].key === "charts" && clear && !!chartsShown
    // Single keys are letters while something is being typed.
    readonly property bool typing: garden.typing || dictionary.typing || lookPage.typing || (!!chartsShown && chartsShown.typing)
    readonly property bool onSky: pages[page].key === "sky" && clear && !!skyPage.item
    readonly property var chartsShown: chartsPage.item

    // The astronomy is only loaded once somebody looks at a chart or the sky.
    onPageChanged: {
        if (pages[page].key === "charts") chartsPage.active = true
        if (pages[page].key === "sky") skyPage.active = true
    }
    function go(key) { page = pages.findIndex(p => p.key === key) }

    function showCard(index) {
        go("tarot")
        tarot.large = index
    }

    Glossary { id: glossary }
    Cards {
        id: cards
        dictionary: glossary
        texts: Object.assign({}, backend.cardTexts, tarot.deck ? tarot.deck.readings : {})
    }

    Shortcut { sequence: "?"; enabled: !win.typing; onActivated: help.opened ? help.close() : help.open() }
    Shortcut { sequence: "Q"; enabled: !win.typing; onActivated: Qt.quit() }
    Shortcut { sequence: "1"; enabled: !win.typing; onActivated: win.page = 0 }
    Shortcut { sequence: "2"; enabled: !win.typing; onActivated: win.page = 1 }
    Shortcut { sequence: "3"; enabled: !win.typing; onActivated: win.page = 2 }
    Shortcut { sequence: "4"; enabled: !win.typing; onActivated: win.page = 3 }
    Shortcut { sequence: "5"; enabled: !win.typing; onActivated: win.page = 4 }
    Shortcut { sequence: "6"; enabled: !win.typing; onActivated: win.page = 5 }
    Shortcut { sequence: "7"; enabled: !win.typing; onActivated: win.page = 6 }
    Shortcut { sequence: "8"; enabled: !win.typing; onActivated: win.page = 7 }
    Shortcut { sequence: "9"; enabled: !win.typing; onActivated: win.page = 8 }
    Shortcut { sequence: "0"; enabled: !win.typing; onActivated: win.page = 9 }
    Shortcut { sequence: "B"; enabled: !win.typing; onActivated: look.narrow = !look.narrow }
    Shortcut { sequence: "C"; enabled: win.onCharts && !win.typing; onActivated: chartsShown.compare() }
    Shortcut { sequence: "Up"; enabled: win.onCharts && !win.typing; onActivated: chartsShown.step(-1) }
    Shortcut { sequence: "Down"; enabled: win.onCharts && !win.typing; onActivated: chartsShown.step(1) }
    Shortcut { sequence: "/"; enabled: !win.typing && win.clear; onActivated: { win.go("dictionary"); dictionary.search() } }
    Shortcut { sequence: "I"; enabled: win.onToday; onActivated: almanac.explain(almanac.shown) }
    Shortcut { sequence: "Up"; enabled: win.onDictionary; onActivated: dictionary.step(-1) }
    Shortcut { sequence: "Down"; enabled: win.onDictionary; onActivated: dictionary.step(1) }
    Shortcut { sequence: "Left"; enabled: win.onSky; onActivated: skyPage.item.shift(-1) }
    Shortcut { sequence: "Right"; enabled: win.onSky; onActivated: skyPage.item.shift(1) }
    Shortcut { sequence: "Up"; enabled: win.onSky; onActivated: skyPage.item.another(-1) }
    Shortcut { sequence: "Down"; enabled: win.onSky; onActivated: skyPage.item.another(1) }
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
                Layout.preferredWidth: look.narrow ? 60 : 180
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
                            height: Math.min(44, (parent.height - 52) / win.pages.length - 2)
                            radius: Math.min(4, theme.radius)
                            color: win.page === index ? theme.colors.selection : "transparent"
                            Accessible.role: Accessible.PageTab
                            Accessible.name: modelData.label
                            PixelIcon {
                                id: icon
                                anchors.left: parent.left
                                anchors.leftMargin: 6
                                anchors.verticalCenter: parent.verticalCenter
                                picture: tab.modelData.key
                            }
                            Label {
                                visible: !look.narrow
                                anchors.fill: parent
                                anchors.leftMargin: 48
                                anchors.rightMargin: 6
                                verticalAlignment: Text.AlignVCenter
                                text: tab.modelData.label
                                font.pixelSize: 15
                                elide: Text.ElideRight
                            }
                            MouseArea { id: over; anchors.fill: parent; hoverEnabled: true; onClicked: win.page = tab.index }
                            // Beside the picture, so it doesn't hide the others.
                            ToolTip {
                                x: win.rightToLeft ? -width - 10 : tab.width + 10
                                y: (tab.height - height) / 2
                                visible: look.narrow && over.containsMouse
                                delay: 400
                                text: tab.modelData.label
                            }
                        }
                    }
                }
                RowLayout {
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.bottom: parent.bottom
                    anchors.margins: 8
                    spacing: 0
                    Label {
                        visible: !look.narrow
                        Layout.fillWidth: true
                        Layout.leftMargin: 4
                        horizontalAlignment: Text.AlignLeft
                        text: qsTr("? for shortcuts")
                        font.pixelSize: 11
                        opacity: 0.6
                        elide: Text.ElideRight
                    }
                    Rectangle {
                        id: fold
                        objectName: "fold"
                        Layout.preferredWidth: look.narrow ? 44 : 36
                        Layout.preferredHeight: 36
                        radius: Math.min(4, theme.radius)
                        color: foldOver.containsMouse ? theme.colors.selection : "transparent"
                        Accessible.role: Accessible.Button
                        Accessible.name: tip
                        readonly property string tip: look.narrow ? qsTr("Show the names") : qsTr("Only the pictures")
                        Label { anchors.centerIn: parent; text: look.narrow !== win.rightToLeft ? "»" : "«"; font.pixelSize: 20 }
                        MouseArea { id: foldOver; anchors.fill: parent; hoverEnabled: true; onClicked: look.narrow = !look.narrow }
                        ToolTip.visible: foldOver.containsMouse
                        ToolTip.delay: 400
                        ToolTip.text: tip
                    }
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
                    AnimalsPage { id: animals; now: almanac.now }
                    TarotPage { id: tarot }
                    Loader { id: chartsPage; active: false; source: "qrc:/ChartsPage.qml" }
                    HoroscopePage {}
                    MoonPage {}
                    Loader { id: skyPage; active: false; source: "qrc:/SkyPage.qml" }
                    DictionaryPage { id: dictionary }
                    LookPage { id: lookPage }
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

    // A word explained, over whatever page asked.
    Popup {
        id: info
        objectName: "info"
        property alias entry: explained.entry
        function show(key, note) {
            tell(glossary.entry(key), note)
        }
        // Something that isn't in the dictionary, such as a star.
        function tell(entry, note) {
            explained.entry = entry
            explained.note = note || ""
            open()
        }
        anchors.centerIn: Overlay.overlay
        Overlay.modal: Rectangle { color: Qt.alpha("black", 0.6) }
        width: Math.min(560, win.width - 80)
        modal: true
        focus: true
        padding: 28
        background: Rectangle {
            color: theme.background
            border.color: theme.accent
            radius: theme.radius
        }
        contentItem: ColumnLayout {
            LayoutMirroring.enabled: win.rightToLeft
            LayoutMirroring.childrenInherit: true
            spacing: 12
            Entry { id: explained; objectName: "explained"; Layout.fillWidth: true }
            RowLayout {
                Layout.fillWidth: true
                Button {
                    objectName: "toDictionary"
                    visible: !!info.entry && info.entry.key !== ""
                    flat: true
                    text: qsTr("Open in the dictionary")
                    Material.roundedScale: theme.radius
                    onClicked: {
                        info.close()
                        win.go("dictionary")
                        dictionary.show(info.entry.key)
                    }
                }
                Item { Layout.fillWidth: true }
                Button { objectName: "closeInfo"; text: qsTr("Close"); Material.roundedScale: theme.radius; onClicked: info.close() }
            }
        }
    }

    Popup {
        id: help
        objectName: "help"
        anchors.centerIn: Overlay.overlay
        Overlay.modal: Rectangle { color: Qt.alpha("black", 0.6) }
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
                    { keys: "1 – 9, 0", action: qsTr("Go to a page, in the order of the list") },
                    { keys: "B", action: qsTr("Sidebar with or without names") },
                    { keys: "/", action: qsTr("Look something up") },
                    { keys: "I", action: qsTr("More about the holiday") },
                    { keys: "↑ ↓", action: qsTr("Another deck, chart, word or night") },
                    { keys: "C", action: qsTr("One chart, or two compared") },
                    { keys: "U", action: qsTr("Use the deck") },
                    { keys: "L", action: qsTr("See the cards one by one, or go back") },
                    { keys: "← →", action: qsTr("Go round the year, through the cards or the night") },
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
