import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

ApplicationWindow {
    id: win
    width: 1060
    height: 760
    minimumWidth: 800 * look.zoom
    minimumHeight: 460 * look.zoom
    visible: true
    title: "Almanac"
    color: theme.background
    font.family: look.textFont
    // Figures of one width, so tables and times line up.
    font.features: ({ "tnum": 1 })

    Material.theme: theme.light ? Material.Light : Material.Dark
    Material.accent: theme.accent
    Material.background: theme.background
    Material.foreground: theme.foreground

    readonly property bool rightToLeft: Qt.application.layoutDirection === Qt.RightToLeft

    property int page: 0
    // The time, a minute old at most while anybody looks.
    property real minute: Date.now()
    Timer { interval: 60000; repeat: true; running: win.foreground; triggeredOnStart: true; onTriggered: win.minute = Date.now() }
    property bool ready: false
    Component.onCompleted: ready = true
    readonly property bool foreground: ready && visible && active && visibility !== Window.Minimized
    onForegroundChanged: weather.setForeground(foreground)
    readonly property var pages: [
        { key: "almanac", label: qsTr("Today") },
        { key: "weather", label: qsTr("Weather") },
        { key: "map", label: qsTr("Rain map") },
        { key: "garden", label: qsTr("Garden") },
        { key: "animals", label: qsTr("Animals") },
        { key: "fishing", label: qsTr("Fishing") },
        { key: "hunting", label: qsTr("Hunting") },
        { key: "moon", label: qsTr("Moon") },
        { key: "sky", label: qsTr("Night sky") },
        { key: "tarot", label: qsTr("Tarot") },
        { key: "charts", label: qsTr("Charts") },
        { key: "horoscope", label: qsTr("Horoscope") },
        { key: "journal", label: qsTr("Journal") },
        { key: "dictionary", label: qsTr("Dictionary") },
        { key: "look", label: qsTr("Settings") }
    ]
    // Some people would rather do without these.
    function wanted(key) { return key === "tarot" ? look.tarot : key === "charts" ? look.astrology : key === "horoscope" ? look.astrology : key === "fishing" ? look.fishing : key === "hunting" ? look.hunting : true }
    readonly property var tabs: pages.map((p, i) => i).filter(i => wanted(pages[i].key))
    function open(nth) { if (nth < tabs.length) page = tabs[nth] }
    onTabsChanged: if (!wanted(pages[page].key)) page = 0
    readonly property bool clear: !setup.active && !help.opened && !info.opened && !dayWeather.opened
    readonly property bool onToday: pages[page].key === "almanac" && clear
    readonly property bool onTarot: pages[page].key === "tarot" && clear
    readonly property bool onDictionary: pages[page].key === "dictionary" && clear
    readonly property bool onCharts: pages[page].key === "charts" && clear && !!chartsShown
    // Single keys are letters while something is being typed.
    // Only on the page in view: a field on a hidden one keeps its focus.
    readonly property bool typing: setup.active || [weatherPage, garden, dictionary, lookPage].some(p => p.visible && p.typing)
        || [chartsPage, skyPage, fishingPage, huntingPage, moonPage, journalPage].some(p => p.visible && !!p.item && p.item.typing)
    readonly property bool onSky: pages[page].key === "sky" && clear && !!skyPage.item
    readonly property bool onMap: pages[page].key === "map" && clear && !!mapPage.item
    readonly property var chartsShown: chartsPage.item

    // The astronomy is only loaded once somebody looks at a chart or the sky.
    onPageChanged: {
        // A field on the page left behind would go on taking the keys. Older Qt
        // hands them straight back to it unless it lets go first.
        if (activeFocusItem && activeFocusItem !== contentItem) activeFocusItem.focus = false
        contentItem.forceActiveFocus()
        if (pages[page].key === "charts") chartsPage.active = true
        if (pages[page].key === "sky") skyPage.active = true
        if (pages[page].key === "horoscope") horoscopePage.active = true
        if (pages[page].key === "map") mapPage.active = true
        if (pages[page].key === "moon") moonPage.active = true
        if (pages[page].key === "fishing") fishingPage.active = true
        if (pages[page].key === "hunting") huntingPage.active = true
        if (pages[page].key === "journal") journalPage.active = true
    }
    // The night sky on the whole screen, with nothing round it.
    readonly property bool immersive: pages[page].key === "sky" && !!skyPage.item && skyPage.item.immersive
    onImmersiveChanged: {
        if (immersive) { before = visibility; showFullScreen() }
        else visibility = before === Window.FullScreen || before === Window.Hidden ? Window.Windowed : before
    }
    property int before: Window.Windowed
    function go(key) { if (wanted(key)) page = pages.findIndex(p => p.key === key) }

    // To the journal, with an animal or a plant filled in.
    function saw(thing) {
        go("journal")
        journalPage.item.begin(thing)
    }

    // To the charts, with the form for the user's own birth open.
    function addYourself() {
        go("charts")
        chartsPage.item.edit(true, null)
    }

    // A card in large, from the deck last looked at, or the one named.
    function showCard(index, slug) {
        go("tarot")
        if (slug) tarot.looking = slug
        tarot.large = index
    }

    Glossary { id: glossary }
    Greenery { id: greenery }
    Cards {
        id: cards
        dictionary: glossary
        texts: Object.assign({}, backend.cardTexts, tarot.deck ? tarot.deck.readings : {})
    }

    Shortcut { sequence: "?"; enabled: !win.typing; onActivated: help.opened ? help.close() : help.open() }
    Shortcut { sequence: "Q"; enabled: !win.typing; onActivated: Qt.quit() }
    Shortcut { sequence: "1"; enabled: !win.typing; onActivated: win.open(0) }
    Shortcut { sequence: "2"; enabled: !win.typing; onActivated: win.open(1) }
    Shortcut { sequence: "3"; enabled: !win.typing; onActivated: win.open(2) }
    Shortcut { sequence: "4"; enabled: !win.typing; onActivated: win.open(3) }
    Shortcut { sequence: "5"; enabled: !win.typing; onActivated: win.open(4) }
    Shortcut { sequence: "6"; enabled: !win.typing; onActivated: win.open(5) }
    Shortcut { sequence: "7"; enabled: !win.typing; onActivated: win.open(6) }
    Shortcut { sequence: "8"; enabled: !win.typing; onActivated: win.open(7) }
    Shortcut { sequence: "9"; enabled: !win.typing; onActivated: win.open(8) }
    Shortcut {
        sequence: ","
        enabled: !win.typing
        onActivated: win.go("look")
    }
    Shortcut { sequence: "0"; enabled: !win.typing; onActivated: win.open(9) }
    Shortcut { sequence: "J"; enabled: !win.typing; onActivated: win.go("journal") }
    Shortcut { sequence: "B"; enabled: !win.typing; onActivated: look.narrow = !look.narrow }
    Shortcut { sequence: "C"; enabled: win.onCharts && !win.typing; onActivated: chartsShown.compare() }
    Shortcut { sequence: "Up"; enabled: win.onCharts && !win.typing; onActivated: chartsShown.step(-1) }
    Shortcut { sequence: "Down"; enabled: win.onCharts && !win.typing; onActivated: chartsShown.step(1) }
    Shortcut { sequence: "/"; enabled: !win.typing && win.clear; onActivated: { win.go("dictionary"); dictionary.search() } }
    Shortcut { sequence: "I"; enabled: win.onToday; onActivated: almanac.explain(almanac.shown) }
    Shortcut { sequence: "Up"; enabled: win.onDictionary; onActivated: dictionary.step(-1) }
    Shortcut { sequence: "Down"; enabled: win.onDictionary; onActivated: dictionary.step(1) }
    Shortcut { sequence: "Left"; enabled: win.onSky && !win.typing; onActivated: skyPage.item.shift(-1) }
    Shortcut { sequence: "Right"; enabled: win.onSky && !win.typing; onActivated: skyPage.item.shift(1) }
    Shortcut { sequence: "Up"; enabled: win.onSky && !win.typing; onActivated: skyPage.item.another(-1) }
    Shortcut { sequence: "Down"; enabled: win.onSky && !win.typing; onActivated: skyPage.item.another(1) }
    Shortcut { sequence: "V"; enabled: win.onSky && !win.typing; onActivated: look.skyDome = !look.skyDome }
    Shortcut { sequence: "M"; enabled: win.onSky && !win.typing; onActivated: skyPage.item.immerse() }
    Shortcut { sequence: "Escape"; enabled: win.onSky && win.immersive; onActivated: skyPage.item.immersive = false }
    Shortcut { sequence: "F"; enabled: win.onSky && !win.typing; onActivated: skyPage.item.wide = !skyPage.item.wide }
    Shortcut { sequence: "N"; enabled: win.onSky && !win.typing; onActivated: skyPage.item.face(0) }
    Shortcut { sequence: "E"; enabled: win.onSky && !win.typing; onActivated: skyPage.item.face(90) }
    Shortcut { sequence: "S"; enabled: win.onSky && !win.typing; onActivated: skyPage.item.face(180) }
    Shortcut { sequence: "W"; enabled: win.onSky && !win.typing; onActivated: skyPage.item.face(270) }
    Shortcut { sequence: "Shift+Left"; enabled: win.onSky && !win.typing; onActivated: skyPage.item.turn(-1, 0) }
    Shortcut { sequence: "Shift+Right"; enabled: win.onSky && !win.typing; onActivated: skyPage.item.turn(1, 0) }
    Shortcut { sequence: "Shift+Up"; enabled: win.onSky && !win.typing; onActivated: skyPage.item.turn(0, 1) }
    Shortcut { sequence: "Shift+Down"; enabled: win.onSky && !win.typing; onActivated: skyPage.item.turn(0, -1) }
    Shortcut { sequences: ["+", "="]; enabled: win.onSky && !win.typing; onActivated: skyPage.item.zoom(0.8) }
    Shortcut { sequence: "-"; enabled: win.onSky && !win.typing; onActivated: skyPage.item.zoom(1.25) }
    Shortcut { sequence: "Left"; enabled: win.onMap; onActivated: mapPage.item.go(-1, 0) }
    Shortcut { sequence: "Right"; enabled: win.onMap; onActivated: mapPage.item.go(1, 0) }
    Shortcut { sequence: "Up"; enabled: win.onMap; onActivated: mapPage.item.go(0, -1) }
    Shortcut { sequence: "Down"; enabled: win.onMap; onActivated: mapPage.item.go(0, 1) }
    Shortcut { sequences: ["+", "="]; enabled: win.onMap; onActivated: mapPage.item.closer(0.5) }
    Shortcut { sequence: "-"; enabled: win.onMap; onActivated: mapPage.item.closer(-0.5) }
    Shortcut { sequence: "H"; enabled: win.onMap; onActivated: mapPage.item.home() }
    Shortcut { sequence: "Space"; enabled: win.onMap && !win.typing; onActivated: mapPage.item.play() }
    Shortcut { sequence: "V"; enabled: win.onMap; onActivated: look.mapKind = look.mapKind === "metro" ? "terrain" : "metro" }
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
        width: parent.width / look.zoom
        height: parent.height / look.zoom
        scale: look.zoom
        transformOrigin: Item.TopLeft
        LayoutMirroring.enabled: win.rightToLeft
        LayoutMirroring.childrenInherit: true

        // The first start, instead of the pages.
        Loader {
            id: setup
            objectName: "setup"
            anchors.fill: parent
            active: !look.started
            source: "qrc:/Welcome.qml"
            onActiveChanged: win.page = 0
        }

        RowLayout {
            anchors.fill: parent
            visible: !setup.active
            spacing: 0

            Panel {
                visible: !win.immersive
                // Wide enough for the longest name, whatever the language.
                Layout.preferredWidth: look.narrow ? 60 : Math.max(180, Math.min(260, names.widest + 76))
                FontMetrics {
                    id: names
                    font.family: win.font.family
                    font.pixelSize: 15
                    // Reading the height makes it follow the font.
                    readonly property real widest: height > 0 ? win.pages.reduce((most, page) => Math.max(most, advanceWidth(page.label)), 0) : 0
                }
                Layout.fillHeight: true
                notch: 0

                Column {
                    anchors.fill: parent
                    anchors.margins: 8
                    spacing: 2
                    Repeater {
                        model: win.pages
                        delegate: Panel {
                            id: tab
                            required property int index
                            required property var modelData
                            objectName: "page." + modelData.key
                            visible: win.tabs.includes(index)
                            width: parent.width
                            height: Math.min(44, (parent.height - 52) / win.tabs.length - 2)
                            color: win.page === index ? theme.colors.selection : over.containsMouse ? Qt.alpha(theme.colors.selection, 0.45) : "transparent"
                            edge: win.page === index ? Qt.alpha(theme.accent, 0.55) : "transparent"
                            Accessible.role: Accessible.PageTab
                            Accessible.name: modelData.label
                            PixelIcon {
                                id: icon
                                anchors.left: parent.left
                                anchors.leftMargin: 6
                                height: Math.min(implicitHeight, tab.height)
                                anchors.verticalCenter: parent.verticalCenter
                                picture: tab.modelData.key === "weather" ? "weather_partly" : tab.modelData.key === "animals" && lines ? "page_animals" : tab.modelData.key
                                ink: win.page === tab.index ? theme.accent : theme.foreground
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
                        wrapMode: Text.Wrap
                    }
                    Panel {
                        id: fold
                        objectName: "fold"
                        Layout.preferredWidth: look.narrow ? 44 : 36
                        Layout.preferredHeight: 36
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
                    WeatherPage { id: weatherPage }
                    Loader { id: mapPage; objectName: "mapPage"; active: false; source: "qrc:/MapPage.qml" }
                    GardenPage { id: garden; now: almanac.now }
                    AnimalsPage { id: animals; now: almanac.now }
                    Loader { id: fishingPage; active: false; Component.onCompleted: setSource("qrc:/OutdoorPage.qml", { fishing: true }) }
                    Loader { id: huntingPage; active: false; Component.onCompleted: setSource("qrc:/OutdoorPage.qml", { fishing: false }) }
                    Loader { id: moonPage; active: false; source: "qrc:/MoonPage.qml" }
                    Loader { id: skyPage; active: false; source: "qrc:/SkyPage.qml" }
                    TarotPage { id: tarot }
                    Loader { id: chartsPage; active: false; source: "qrc:/ChartsPage.qml" }
                    Loader { id: horoscopePage; active: false; source: "qrc:/HoroscopePage.qml" }
                    Loader { id: journalPage; active: false; source: "qrc:/JournalPage.qml" }
                    DictionaryPage { id: dictionary; objectName: "dictionaryPage" }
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
                        PixelButton {
                            text: qsTr("Dismiss")
                            flat: true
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
        width: Math.min(560, win.width / look.zoom - 80)
        scale: look.zoom
        enter: Transition {}
        exit: Transition {}
        modal: true
        focus: true
        padding: 28
        background: Panel {
            color: theme.background
            edge: theme.accent
            notch: 4
            density: 0
        }
        contentItem: ColumnLayout {
            LayoutMirroring.enabled: win.rightToLeft
            LayoutMirroring.childrenInherit: true
            spacing: 12
            Flickable {
                id: explanation
                Layout.fillWidth: true
                Layout.preferredHeight: Math.min(contentHeight, win.height / look.zoom - 160)
                contentHeight: explained.implicitHeight
                clip: true
                boundsBehavior: Flickable.StopAtBounds
                ScrollBar.vertical: ScrollBar {}
                Entry {
                    id: explained
                    objectName: "explained"
                    width: parent.width
                    onEntryChanged: explanation.contentY = 0
                }
            }
            RowLayout {
                visible: !!info.entry && (info.entry.group === "animal" || !!info.entry.grow)
                PixelButton {
                    objectName: "sawOne"
                    visible: !!info.entry && info.entry.group === "animal"
                    text: qsTr("I saw one")
                    onClicked: { const animal = info.entry; info.close(); win.saw({ kind: "animal", name: animal.name, group: animal.kind || "" }) }
                }
                PixelButton {
                    objectName: "growOne"
                    visible: !!info.entry && !!info.entry.grow
                    text: qsTr("Add to my plants")
                    onClicked: { const key = info.entry.grow; info.close(); win.go("garden"); garden.grow(key) }
                }
            }
            RowLayout {
                Layout.fillWidth: true
                PixelButton {
                    objectName: "toDictionary"
                    visible: !!info.entry && dictionary.all.some(e => e.key === info.entry.key)
                    flat: true
                    text: qsTr("Open in the dictionary")
                    onClicked: {
                        info.close()
                        win.go("dictionary")
                        dictionary.show(info.entry.key)
                    }
                }
                Item { Layout.fillWidth: true }
                PixelButton { objectName: "closeInfo"; text: qsTr("Close"); onClicked: info.close() }
            }
        }
    }

    DayWeather { id: dayWeather; objectName: "dayWeather" }

    Popup {
        id: help
        objectName: "help"
        scale: look.zoom
        enter: Transition {}
        exit: Transition {}
        anchors.centerIn: Overlay.overlay
        Overlay.modal: Rectangle { color: Qt.alpha("black", 0.6) }
        modal: true
        focus: true
        padding: 24
        background: Panel {
            color: theme.background
            edge: theme.colors.selection
            notch: 4
            density: 0
        }

        ColumnLayout {
            spacing: 8
            // A popup is not an Item and doesn't inherit the window's
            // mirroring, so its content opts in.
            LayoutMirroring.enabled: win.rightToLeft
            LayoutMirroring.childrenInherit: true

            Repeater {
                model: [
                    { keys: ",", action: qsTr("Settings") },
                    { keys: "1 – 9, 0", action: qsTr("Go to a page, in the order of the list") },
                    { keys: "B", action: qsTr("Sidebar with or without names") },
                    { keys: "/", action: qsTr("Look something up") },
                    { keys: "J", action: qsTr("The journal") },
                    { keys: "I", action: qsTr("More about the holiday") },
                    { keys: "↑ ↓", action: qsTr("Another deck, chart, word or night") },
                    { keys: "C", action: qsTr("One chart, or two compared"), page: "charts" },
                    { keys: "U", action: qsTr("Use the deck"), page: "tarot" },
                    { keys: "L", action: qsTr("See the cards one by one, or go back"), page: "tarot" },
                    { keys: "← →", action: qsTr("Go round the year, through the cards or the night") },
                    { keys: "V", action: qsTr("The night sky as a dome or a circle, the map as terrain or metro") },
                    { keys: "N E S W", action: qsTr("Face that way") },
                    { keys: "Shift ← ↑ → ↓", action: qsTr("Look around the dome") },
                    { keys: "+ −", action: qsTr("Zoom the dome or the map") },
                    { keys: "← ↑ → ↓", action: qsTr("Move the map") },
                    { keys: "H", action: qsTr("The map back to your town") },
                    { keys: "Space", action: qsTr("Play the past hour of rain") },
                    { keys: "M", action: qsTr("The dome on the whole screen") },
                    { keys: "F", action: qsTr("Night sky with or without details") },
                    { keys: "?", action: qsTr("Show or hide the shortcuts") },
                    { keys: "Q", action: qsTr("Quit") }
                ].filter(k => win.wanted(k.page))
                delegate: RowLayout {
                    required property var modelData
                    spacing: 24

                    Label {
                        Layout.preferredWidth: 120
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
