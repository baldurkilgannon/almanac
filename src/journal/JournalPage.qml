import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts
import "Moon.js" as Moon
import "Garden.js" as Garden
import "Pixels.js" as Pixels

// What the user saw, when and roughly where.
Flickable {
    id: root

    readonly property bool typing: name.activeFocus || date.activeFocus || time.activeFocus || place.activeFocus || note.activeFocus || filter.activeFocus
    // The one in the form: null for none, {} for a new one.
    property var editing: null
    property string wrong
    property bool sure: false
    readonly property var kinds: [{ value: "animal", label: qsTr("Animal") }, { value: "plant", label: qsTr("Plant") }, { value: "sky", label: qsTr("Sky and weather") }, { value: "note", label: qsTr("Something else") }]
    readonly property string sought: filter.text.trim().toLowerCase()
    readonly property var shown: journal.entries.filter(e => sought === "" || [e.name, e.place, e.note].some(t => t.toLowerCase().includes(sought)))
    // Only so many at first, so a long journal opens quickly.
    property int most: 40

    // Animals the user knows by name already, those about now, and those of the lore.
    readonly property var animals: {
        const names = journal.entries.filter(e => e.kind === "animal").map(e => e.name).concat(wildlife.birds.concat(wildlife.others).map(a => a.name), glossary.entries.filter(e => e.group === "animal").map(e => e.name))
        return names.filter((n, i) => names.findIndex(m => m.toLowerCase() === n.toLowerCase()) === i)
    }

    function begin(entry) {
        const now = new Date()
        if (!editing) was = contentY
        editing = entry || {}
        sure = false
        wrong = ""
        kind.value = editing.kind || "animal"
        name.text = editing.name || ""
        date.text = editing.date || Qt.formatDate(now, "yyyy-MM-dd")
        time.text = editing.id ? clock(editing.time) : now.toLocaleTimeString(Qt.locale("en_US"), weather.imperial ? "h:mm AP" : "HH:mm")
        place.text = editing.id ? editing.place : weather.place.name || ""
        note.text = editing.note || ""
        contentY = 0
        if (name.text === "") name.forceActiveFocus()
        else place.forceActiveFocus()
    }
    // Back to where the user was in the list.
    property real was: 0
    function finish() {
        editing = null
        for (const field of [name, date, time, place, note]) field.focus = false
        Qt.callLater(() => { contentY = Math.max(0, Math.min(was, contentHeight - height)) })
    }
    function moment(entry) {
        const d = entry.date.split("-"), t = entry.time ? entry.time.split(":") : [12, 0]
        return new Date(d[0], d[1] - 1, d[2], t[0], t[1]).getTime()
    }
    // The class of an animal as iNaturalist has it, which says what picture suits it.
    function groupOf(text) {
        const same = a => a.name.toLowerCase() === text.trim().toLowerCase()
        const found = wildlife.birds.concat(wildlife.others).find(same) || journal.entries.find(e => e.kind === "animal" && e.group && same(e))
        return found ? found.group : ""
    }
    function submit() {
        const entry = { id: editing.id || "", kind: kind.value, name: name.text, group: kind.value === "animal" ? groupOf(name.text) || editing.group || "" : "", date: date.text, time: time.text, place: place.text, note: note.text }
        // The weather of that hour goes along if it is known; what is there stays while the moment does.
        const at = journal.readTime(entry.time), known = /^\d{4}-\d\d-\d\d$/.test(entry.date) && at ? weather.townHour(moment({ date: entry.date, time: at })) : 0
        const was = editing.id && editing.date === entry.date && editing.time === at
        const hour = was ? editing : weather.place.name && known ? weather.hours.find(h => h.time === known) : null
        if (hour) for (const key of ["temperature", "code"]) if (hour[key] !== undefined) entry[key] = hour[key]
        wrong = journal.write(entry)
        if (wrong === "") finish()
    }
    function clock(hhmm) {
        if (!hhmm) return ""
        const t = hhmm.split(":")
        return new Date(2027, 0, 1, t[0], t[1]).toLocaleTimeString(Qt.locale("en_US"), weather.imperial ? "h:mm AP" : "HH:mm")
    }
    function picture(entry) {
        if (entry.kind === "plant") return "garden"
        if (entry.kind === "sky") return entry.code === undefined ? "sky" : "weather_" + Garden.picture(entry.code, entry.time !== "" && (entry.time < "06:00" || entry.time > "20:00"))
        if (entry.kind === "note") return "journal"
        const lore = glossary.entries.find(e => e.group === "animal" && e.name.toLowerCase() === entry.name.toLowerCase())
        return lore ? lore.icon : Pixels.guess(entry.name, entry.group)
    }
    // Reading the language makes dates follow a switch.
    function day(ms, format) { return translator.language ? new Date(ms).toLocaleString(Qt.locale(), format) : "" }

    contentHeight: column.implicitHeight + 56
    boundsBehavior: Flickable.StopAtBounds
    ScrollBar.vertical: ScrollBar {}
    onVisibleChanged: if (visible) journal.reload()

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
                Title { Layout.fillWidth: true; text: qsTr("Journal") }
                Text_ { opacity: 0.75; text: qsTr("What you saw, when and where. It stays on this computer.") }
            }
            PixelButton { objectName: "addEntry"; visible: !root.editing && journal.problem !== "broken"; highlighted: true; text: qsTr("Write something down"); onClicked: root.begin(null) }
        }
        Text_ {
            objectName: "journalBroken"
            visible: journal.problem === "broken"
            textFormat: Text.PlainText
            color: theme.colors.red || theme.foreground
            text: qsTr("The journal can't be read, so nothing is changed in it. The file is %1.").arg(journal.file)
        }

        Panel {
            visible: !!root.editing
            Layout.fillWidth: true
            Layout.maximumWidth: 820
            implicitHeight: form.implicitHeight + 32
            edge: Qt.alpha(theme.foreground, 0.28)
            ColumnLayout {
                id: form
                x: 16
                y: 16
                width: parent.width - 32
                spacing: 12
                Choice { id: kind; objectName: "entryKind"; options: root.kinds; onChosen: to => value = to }
                PixelField {
                    id: name
                    objectName: "entryWhat"
                    Layout.fillWidth: true
                    maximumLength: 80
                    placeholderText: qsTr("What did you see?")
                    onAccepted: root.submit()
                    Keys.onEscapePressed: root.finish()
                }
                Suggestions {
                    Layout.fillWidth: true
                    typed: name.text
                    eager: name.activeFocus
                    names: !root.editing ? [] : kind.value === "animal" ? root.animals : kind.value === "plant" ? greenery.all : []
                    onPicked: text => { name.text = text; place.forceActiveFocus() }
                }
                RowLayout {
                    Layout.fillWidth: true
                    spacing: 8
                    PixelField { id: date; objectName: "entryDate"; Layout.preferredWidth: 160; maximumLength: 10; placeholderText: qsTr("Date"); onAccepted: root.submit() }
                    PixelField { id: time; objectName: "entryTime"; Layout.preferredWidth: 140; maximumLength: 10; placeholderText: qsTr("Time"); onAccepted: root.submit() }
                    PixelField { id: place; objectName: "entryPlace"; Layout.fillWidth: true; maximumLength: 120; placeholderText: qsTr("Roughly where"); onAccepted: root.submit() }
                }
                TextArea {
                    id: note
                    objectName: "entryNote"
                    Layout.fillWidth: true
                    Layout.minimumHeight: 84
                    padding: 14
                    wrapMode: TextEdit.Wrap
                    textFormat: TextEdit.PlainText
                    Accessible.name: hint.text
                    // Material's own hint would float up over the frame.
                    Label { id: hint; x: 16; y: 14; visible: note.text === "" && note.preeditText === ""; opacity: 0.5; text: qsTr("Anything else worth remembering") }
                    // Tab goes on to the buttons.
                    KeyNavigation.priority: KeyNavigation.BeforeItem
                    KeyNavigation.tab: save
                    Keys.onEscapePressed: root.finish()
                    background: Panel { color: theme.light ? Qt.darker(theme.background, 1.04) : Qt.darker(theme.background, 1.25); edge: note.activeFocus ? theme.accent : Qt.alpha(theme.foreground, 0.28); density: 0 }
                }
                Text_ {
                    objectName: "entryWrong"
                    visible: root.wrong !== ""
                    color: theme.colors.red || theme.foreground
                    text: ({ name: qsTr("Say what you saw."), date: qsTr("Enter a date like %1.").arg("2026-12-28"), time: qsTr("Enter a time like %1, or leave it empty.").arg(weather.imperial ? "6:30 pm" : "18:30"),
                        future: qsTr("That hasn't happened yet."), full: qsTr("The journal is full.") })[root.wrong] || qsTr("It couldn't be saved.")
                }
                Flow {
                    Layout.fillWidth: true
                    spacing: 8
                    PixelButton { id: save; objectName: "saveEntry"; highlighted: true; text: qsTr("Save"); onClicked: root.submit() }
                    PixelButton { flat: true; text: qsTr("Cancel"); onClicked: root.finish() }
                    PixelButton {
                        objectName: "removeEntry"
                        visible: !!root.editing && !!root.editing.id
                        flat: true
                        text: root.sure ? qsTr("Really remove it?") : qsTr("Remove")
                        onClicked: { if (root.sure) { if (journal.remove(root.editing.id)) root.finish() } else root.sure = true }
                    }
                }
            }
        }

        Text_ {
            visible: journal.entries.length === 0 && !root.editing && journal.problem === ""
            opacity: 0.75
            text: qsTr("Nothing yet. A fox at the end of the road, the first swallow, a frost that came early: write it down, and next year you can look back.")
        }
        Text_ { objectName: "journalUnsaved"; visible: journal.problem === "save"; color: theme.colors.red || theme.foreground; text: qsTr("It couldn't be saved.") }
        PixelField { id: filter; objectName: "journalFilter"; visible: journal.entries.length > 5 || text !== ""; Layout.fillWidth: true; Layout.maximumWidth: 360; maximumLength: 60; placeholderText: qsTr("Find in the journal"); Keys.onEscapePressed: { clear(); focus = false } }
        Text_ { visible: root.sought !== "" && root.shown.length === 0; opacity: 0.75; text: qsTr("Nothing like that in the journal.") }

        Repeater {
            model: root.shown.slice(0, root.most)
            ColumnLayout {
                id: entry
                required property var modelData
                required property int index
                readonly property real ms: root.moment(modelData)
                objectName: "entry." + index
                Layout.fillWidth: true
                Layout.maximumWidth: 820
                spacing: 10
                Title {
                    visible: entry.index === 0 || root.shown[entry.index - 1].date.slice(0, 7) !== entry.modelData.date.slice(0, 7)
                    small: true
                    text: root.day(entry.ms, "MMMM yyyy")
                }
                RowLayout {
                    Layout.fillWidth: true
                    spacing: 14
                    PixelIcon { Layout.alignment: Qt.AlignTop; picture: root.picture(entry.modelData) }
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 3
                        Text_ { objectName: "entryTitle." + entry.index; textFormat: Text.PlainText; text: entry.modelData.name }
                        Text_ {
                            objectName: "entryFacts." + entry.index
                            textFormat: Text.PlainText
                            font.pixelSize: 12
                            opacity: 0.7
                            text: [root.day(entry.ms, "ddd d MMM") + (entry.modelData.time ? ", " + root.clock(entry.modelData.time) : ""), entry.modelData.place,
                                entry.modelData.temperature === undefined ? "" : Garden.degrees(entry.modelData.temperature, weather.imperial).toLocaleString(Qt.locale(), "f", 0) + "°" + (entry.modelData.code === undefined ? "" : " " + dayWeather.words(entry.modelData.code)),
                                glossary.entry(Moon.nameKey(entry.ms).slice(6)).name].filter(s => !!s).join("  ·  ")
                        }
                        Text_ { visible: text !== ""; textFormat: Text.PlainText; lineHeight: 1.2; text: entry.modelData.note }
                    }
                    PixelButton { objectName: "editEntry." + entry.index; Layout.alignment: Qt.AlignTop; flat: true; text: qsTr("Edit"); onClicked: root.begin(entry.modelData) }
                }
            }
        }
        PixelButton { visible: root.shown.length > root.most; text: qsTr("Show older ones"); onClicked: root.most += 40 }
    }
}
