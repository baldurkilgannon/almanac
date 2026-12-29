import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// Every entry in one list, by subject or by letter, and the one picked beside it.
Item {
    id: root

    readonly property bool typing: field.activeFocus
    property bool byLetter: false
    property string chosen: ""
    readonly property var hidden: (look.tarot ? [] : ["tarot", "card"]).concat(look.astrology ? [] : ["sign", "planet", "house", "aspect", "chart"])
        .concat(look.year === "calendar" ? ["wheel", "feast"] : look.year === "wheel" ? ["holiday"] : [])
    readonly property var all: glossary.entries.concat(look.tarot ? cards.entries() : []).filter(e => !hidden.includes(e.group))
    readonly property var entry: all.find(e => e.key === chosen) || all[0]
    readonly property var matching: {
        const wanted = field.text.trim().toLocaleLowerCase()
        if (wanted === "") return all
        // Names first, then those that only mention it.
        const named = all.filter(e => e.name.toLocaleLowerCase().includes(wanted))
        return named.concat(all.filter(e => !named.includes(e) && e.text.toLocaleLowerCase().includes(wanted)))
    }
    // The list as shown: entries under headings, or best match first in a search.
    readonly property var rows: {
        if (field.text.trim() !== "") return matching
        const list = []
        if (byLetter) {
            let letter = ""
            const plain = e => e.name.replace(/^The /, "")
            matching.slice().sort((a, b) => plain(a).localeCompare(plain(b))).forEach(e => {
                const first = plain(e)[0].toUpperCase(), head = /[0-9]/.test(first) ? "0-9" : first
                if (head !== letter) list.push({ heading: letter = head })
                list.push(e)
            })
        } else glossary.groups.forEach(g => {
            const inside = matching.filter(e => e.group === g.key)
            if (inside.length > 0) list.push({ heading: g.label }, ...inside)
        })
        return list
    }

    function search() { field.forceActiveFocus(); field.selectAll() }
    function show(key) {
        field.clear()
        chosen = key
        list.positionViewAtIndex(rows.findIndex(r => r.key === key), ListView.Center)
    }
    function step(by) {
        const names = rows.filter(r => r.key), at = names.findIndex(r => r.key === chosen)
        if (names.length === 0) return
        chosen = names[at < 0 ? 0 : Math.max(0, Math.min(names.length - 1, at + by))].key
        list.positionViewAtIndex(rows.findIndex(r => r.key === chosen), ListView.Contain)
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 28
        spacing: 20

        RowLayout {
            Layout.fillWidth: true
            spacing: 16
            Title { Layout.fillWidth: true; text: qsTr("Dictionary") }
            Choice {
                objectName: "order"
                options: [{ value: false, label: qsTr("By subject") }, { value: true, label: qsTr("A to Z") }]
                value: root.byLetter
                onChosen: value => { root.byLetter = value; list.positionViewAtBeginning() }
            }
        }
        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 32

            ColumnLayout {
                Layout.preferredWidth: 270
                Layout.maximumWidth: 270
                Layout.fillHeight: true
                spacing: 12
                PixelField {
                    id: field
                    objectName: "search"
                    Layout.fillWidth: true
                    maximumLength: 60
                    placeholderText: qsTr("Look something up")
                    font.family: win.font.family
                    onTextEdited: { if (root.matching.length > 0 && text.trim() !== "") root.chosen = root.matching[0].key; list.positionViewAtBeginning() }
                    onAccepted: focus = false
                    Keys.onEscapePressed: { clear(); focus = false }
                    Keys.onUpPressed: root.step(-1)
                    Keys.onDownPressed: root.step(1)
                }
                Label { visible: root.rows.length === 0; Layout.fillWidth: true; wrapMode: Text.Wrap; horizontalAlignment: Text.AlignLeft; opacity: 0.7; text: qsTr("Nothing by that name.") }
                ListView {
                    id: list
                    objectName: "entries"
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    boundsBehavior: Flickable.StopAtBounds
                    model: root.rows
                    ScrollBar.vertical: ScrollBar {}
                    delegate: Panel {
                        id: row
                        required property var modelData
                        readonly property bool heading: modelData.heading !== undefined
                        width: ListView.view.width
                        height: heading ? 40 : 32
                        color: !heading && modelData.key === root.entry.key ? theme.colors.selection : "transparent"
                        Label {
                            anchors.fill: parent
                            anchors.leftMargin: row.heading ? 0 : 12
                            anchors.rightMargin: 14
                            anchors.bottomMargin: row.heading ? 6 : 0
                            verticalAlignment: row.heading ? Text.AlignBottom : Text.AlignVCenter
                            horizontalAlignment: Text.AlignLeft
                            textFormat: Text.PlainText
                            text: row.heading ? row.modelData.heading : row.modelData.name
                            color: row.heading ? theme.accent : theme.foreground
                            elide: Text.ElideRight
                            fontSizeMode: Text.HorizontalFit
                            minimumPixelSize: 10
                        }
                        MouseArea { anchors.fill: parent; enabled: !row.heading; cursorShape: Qt.PointingHandCursor; onClicked: root.chosen = row.modelData.key }
                    }
                }
            }
            Flickable {
                Layout.fillWidth: true
                Layout.fillHeight: true
                contentHeight: shown.implicitHeight
                clip: true
                boundsBehavior: Flickable.StopAtBounds
                ColumnLayout {
                    id: shown
                    width: parent.width
                    spacing: 12
                    Entry { objectName: "entry"; Layout.fillWidth: true; Layout.maximumWidth: 620; entry: root.entry }
                    PixelButton {
                        visible: root.entry.card !== undefined
                        text: qsTr("See the card")
                        onClicked: win.showCard(root.entry.card)
                    }
                }
            }
        }
    }
}
