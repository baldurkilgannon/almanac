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
        { key: "tarot", label: qsTr("Tarot") },
        { key: "charts", label: qsTr("Charts") },
        { key: "horoscope", label: qsTr("Horoscope") },
        { key: "moon", label: qsTr("Moon") },
        { key: "dictionary", label: qsTr("Dictionary") },
        { key: "look", label: qsTr("Look") }
    ]
    readonly property bool clear: !help.opened && !info.opened
    readonly property bool onToday: page === 0 && clear
    readonly property bool onTarot: page === 2 && clear
    readonly property bool onDictionary: pages[page].key === "dictionary" && clear
    readonly property bool onCharts: pages[page].key === "charts" && clear && !!chartsShown
    // Single keys are letters while something is being typed.
    readonly property bool typing: garden.typing || dictionary.typing || lookPage.typing || (!!chartsShown && chartsShown.typing)
    readonly property var chartsShown: chartsPage.item

    // The astronomy is only loaded once somebody looks at a chart.
    onPageChanged: if (pages[page].key === "charts") chartsPage.active = true
    function go(key) { page = pages.findIndex(p => p.key === key) }

    function showCard(index) {
        page = 2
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
    Shortcut { sequence: "C"; enabled: win.onCharts && !win.typing; onActivated: chartsShown.compare() }
    Shortcut { sequence: "Up"; enabled: win.onCharts && !win.typing; onActivated: chartsShown.step(-1) }
    Shortcut { sequence: "Down"; enabled: win.onCharts && !win.typing; onActivated: chartsShown.step(1) }
    Shortcut { sequence: "/"; enabled: !win.typing && win.clear; onActivated: { win.go("dictionary"); dictionary.search() } }
    Shortcut { sequence: "I"; enabled: win.onToday; onActivated: almanac.explain(almanac.shown) }
    Shortcut { sequence: "Up"; enabled: win.onDictionary; onActivated: dictionary.step(-1) }
    Shortcut { sequence: "Down"; enabled: win.onDictionary; onActivated: dictionary.step(1) }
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
                    Loader { id: chartsPage; active: false; source: "qrc:/ChartsPage.qml" }
                    HoroscopePage {}
                    MoonPage {}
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
            explained.entry = glossary.entry(key)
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
                    { keys: "1 – 8", action: qsTr("Go to a page, in the order of the list") },
                    { keys: "/", action: qsTr("Look something up") },
                    { keys: "I", action: qsTr("More about the holiday") },
                    { keys: "↑ ↓", action: qsTr("Another deck, chart or word") },
                    { keys: "C", action: qsTr("One chart, or two compared") },
                    { keys: "U", action: qsTr("Use the deck") },
                    { keys: "L", action: qsTr("See the cards one by one, or go back") },
                    { keys: "← →", action: qsTr("Go round the year, or through the cards") },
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
