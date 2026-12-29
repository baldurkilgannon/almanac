import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "Grows.js" as Grows

// The user's own plants, and when each wants water.
ColumnLayout {
    id: root

    readonly property bool typing: name.activeFocus || days.activeFocus
    // The one in the form: null for none, {} for a new one.
    property var editing: null
    property string wrong
    property bool sure: false
    // The day of the clock, so the list follows midnight.
    readonly property string today: Qt.formatDate(new Date(win.minute), "yyyy-MM-dd")
    readonly property var list: journal.plants.map(p => Object.assign({ due: today ? journal.due(p, weather.past.concat(weather.days)) : {}, done: p.watered.includes(today) }, p))
        .sort((a, b) => a.due.days - b.due.days)
    readonly property var thirsty: list.filter(p => p.due.days <= 0)

    function begin(plant) {
        editing = plant || {}
        sure = false
        wrong = ""
        name.text = editing.name || ""
        where.value = editing.where || "bed"
        need.value = editing.need || 2
        fixed.value = (editing.every || 0) > 0
        days.text = editing.every ? String(editing.every) : ""
        name.forceActiveFocus()
    }
    // From the suggestions, with its name and thirst filled in.
    function add(key) {
        begin(null)
        name.text = greenery.name(key)
        need.value = Grows.need(key)
    }
    function finish() { editing = null; name.focus = false; days.focus = false }
    function submit() {
        const every = fixed.value ? parseInt(days.text) : 0
        wrong = fixed.value && !(every >= 1 && every <= 90) ? "days" : journal.keep({ id: editing.id || "", name: name.text, crop: greenery.find(name.text), where: where.value, need: need.value, every: every })
        if (wrong === "") finish()
    }
    function when(due) {
        return due.date === undefined ? qsTr("Resting in the cold") : due.days < 0 ? qsTr("%n days late", "", -due.days) : due.days === 0 ? qsTr("Water today")
            : due.days === 1 ? qsTr("Water tomorrow") : qsTr("Water in %n days", "", due.days)
    }
    readonly property var reasons: ({ rain: qsTr("Rain has put it off"), cool: qsTr("Cool days have put it off"), heat: qsTr("Sooner than usual, in this heat"), wait: qsTr("The soil was still damp") })
    readonly property var places: ({ bed: qsTr("In a bed"), pot: qsTr("In a pot outside"), indoors: qsTr("Indoors") })
    readonly property var thirsts: [qsTr("Likes it dry"), qsTr("Average"), qsTr("Thirsty")]

    spacing: 12

    component Text_: Label {
        Layout.fillWidth: true
        horizontalAlignment: Text.AlignLeft
        wrapMode: Text.Wrap
    }

    RowLayout {
        Layout.fillWidth: true
        spacing: 12
        Title { Layout.fillWidth: true; text: qsTr("My plants"); small: true }
        PixelButton {
            objectName: "waterAll"
            visible: root.thirsty.length > 1
            text: qsTr("I watered them all")
            onClicked: { for (const id of root.thirsty.map(p => p.id)) journal.water(id) }
        }
        PixelButton { objectName: "addPlant"; visible: !root.editing; text: qsTr("Add a plant"); onClicked: root.begin(null) }
    }
    Text_ {
        visible: root.list.length === 0 && !root.editing
        opacity: 0.75
        text: qsTr("Add the plants you look after, and Almanac says when each wants water, going by the rain and the heat.")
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
            PixelField {
                id: name
                objectName: "plantName"
                Layout.fillWidth: true
                maximumLength: 80
                placeholderText: qsTr("Plant")
                onAccepted: root.submit()
                Keys.onEscapePressed: root.finish()
            }
            Suggestions {
                Layout.fillWidth: true
                typed: name.text
                names: root.editing ? greenery.all : []
                onPicked: text => { name.text = text; need.value = Grows.need(greenery.find(text)) }
            }
            Choice {
                id: where
                objectName: "plantWhere"
                options: ["bed", "pot", "indoors"].map(w => ({ value: w, label: root.places[w] }))
                onChosen: to => value = to
            }
            Choice {
                id: fixed
                objectName: "plantFixed"
                options: [{ value: false, label: where.value === "indoors" ? qsTr("Go by its thirst") : qsTr("Go by thirst and weather") }, { value: true, label: qsTr("Every so many days") }]
                onChosen: to => value = to
            }
            Choice {
                id: need
                objectName: "plantNeed"
                visible: !fixed.value
                options: root.thirsts.map((t, i) => ({ value: i + 1, label: t }))
                onChosen: to => value = to
            }
            Text_ {
                visible: !fixed.value
                opacity: 0.75
                font.pixelSize: 12
                text: where.value === "indoors" ? qsTr("About every %n days.", "", journal.usual(where.value, need.value || 2))
                    : qsTr("About every %n days in mild, dry weather. Rain puts it off and heat brings it forward.", "", journal.usual(where.value, need.value || 2))
            }
            PixelField {
                id: days
                objectName: "plantDays"
                visible: !!fixed.value
                Layout.preferredWidth: 180
                maximumLength: 2
                validator: IntValidator { bottom: 1; top: 90 }
                placeholderText: qsTr("Days")
                onAccepted: root.submit()
            }
            Text_ {
                objectName: "plantWrong"
                visible: root.wrong !== ""
                color: theme.colors.red || theme.foreground
                text: root.wrong === "name" ? qsTr("Give the plant a name.") : root.wrong === "days" ? qsTr("Enter 1 to 90 days.") : qsTr("It couldn't be saved.")
            }
            Flow {
                Layout.fillWidth: true
                spacing: 8
                PixelButton { objectName: "savePlant"; highlighted: true; text: qsTr("Save"); onClicked: root.submit() }
                PixelButton { flat: true; text: qsTr("Cancel"); onClicked: root.finish() }
                PixelButton {
                    objectName: "removePlant"
                    visible: !!root.editing && !!root.editing.id
                    flat: true
                    text: root.sure ? qsTr("Really remove it?") : qsTr("Remove")
                    onClicked: { if (root.sure) { if (journal.remove(root.editing.id)) root.finish() } else root.sure = true }
                }
            }
        }
    }

    Text_ { objectName: "plantsUnsaved"; visible: journal.problem === "save"; color: theme.colors.red || theme.foreground; text: qsTr("It couldn't be saved.") }
    Repeater {
        model: root.list
        RowLayout {
            id: plant
            required property var modelData
            required property int index
            readonly property bool now: modelData.due.days <= 0
            objectName: "plant." + index
            Layout.fillWidth: true
            Layout.maximumWidth: 980
            spacing: 14
            PixelIcon { picture: "garden"; opacity: plant.now ? 1 : 0.7 }
            ColumnLayout {
                // By the window, as a width of the layout would go round in circles.
                Layout.preferredWidth: win.width < 1000 ? 180 : 290
                Layout.maximumWidth: Layout.preferredWidth
                spacing: 2
                Text_ { textFormat: Text.PlainText; text: plant.modelData.name }
                Text_ {
                    font.pixelSize: 12
                    opacity: 0.7
                    text: root.places[plant.modelData.where] + "  ·  " + (plant.modelData.every > 0 ? qsTr("Every %n days", "", plant.modelData.every) : root.thirsts[plant.modelData.need - 1])
                }
            }
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2
                Text_ { objectName: "plantDue." + plant.index; color: plant.now ? "#5f9fd0" : theme.foreground; text: root.when(plant.modelData.due) }
                Text_ {
                    visible: text !== ""
                    font.pixelSize: 12
                    opacity: 0.7
                    text: plant.modelData.done ? qsTr("Watered today") : root.reasons[plant.modelData.due.why] || ""
                }
            }
            PixelButton { objectName: "damp." + plant.index; visible: plant.now && plant.modelData.watered.length > 0; flat: true; text: qsTr("Still damp"); onClicked: journal.wait(plant.modelData.id) }
            PixelButton { objectName: "water." + plant.index; visible: !plant.modelData.done; highlighted: plant.now; text: qsTr("Watered"); onClicked: journal.water(plant.modelData.id) }
            PixelButton { visible: plant.modelData.done; flat: true; text: qsTr("Undo"); onClicked: journal.unwater(plant.modelData.id) }
            PixelButton { objectName: "editPlant." + plant.index; flat: true; text: qsTr("Edit"); onClicked: root.begin(plant.modelData) }
        }
    }
    RowLayout {
        visible: root.list.length > 0 && journal.canRemind
        Layout.fillWidth: true
        spacing: 12
        PixelSwitch {
            objectName: "waterReminder"
            text: qsTr("Tell me each day something wants water")
            checked: journal.reminding
            onToggled: { journal.remind(checked, journal.hour); checked = Qt.binding(() => journal.reminding) }
        }
        Choice {
            visible: journal.reminding
            options: [7, 9, 18].map(h => ({ value: h, label: translator.language ? new Date(2027, 0, 1, h).toLocaleTimeString(Qt.locale(), Locale.ShortFormat).replace("\u202f", "\u00a0") : "" }))
            value: journal.hour
            onChosen: to => journal.remind(true, to)
        }
    }
    Text_ { visible: journal.problem === "timer"; color: theme.colors.red || theme.foreground; text: outdoors.boxed ? qsTr("The daily reminder couldn't be set. Your desktop may not let Almanac run in the background.") : qsTr("The daily reminder couldn't be set. It needs systemd.") }
    Text_ {
        visible: root.list.length > 0
        opacity: 0.6
        font.pixelSize: 12
        text: (journal.reminding ? qsTr("The reminder comes as a desktop notification, also when Almanac is closed. It goes by the forecast Almanac fetched last.") + " " : "")
            + (journal.reminding && outdoors.boxed && !outdoors.lasting ? qsTr("After a restart, open Almanac once.") + " " : "")
            + qsTr("This is a rule of thumb. If the soil is damp a finger deep, wait.")
    }
}
