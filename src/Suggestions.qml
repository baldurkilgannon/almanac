import QtQuick
import QtQuick.Controls

// A few names that fit what is being typed, to pick instead of typing on.
Flow {
    id: root

    property string typed
    property var names: []
    property int most: 6
    // Some are offered before anything is typed.
    property bool eager: false
    signal picked(string name)
    readonly property var fitting: {
        const said = typed.trim().toLowerCase()
        if (said === "") return eager ? names.slice(0, most) : []
        const all = names.filter(n => n.toLowerCase().includes(said))
        if (all.some(n => n.toLowerCase() === said)) return []
        // Those that begin with it come first.
        return all.filter(n => n.toLowerCase().startsWith(said)).concat(all.filter(n => !n.toLowerCase().startsWith(said))).slice(0, most)
    }
    spacing: 6
    visible: fitting.length > 0
    Repeater {
        model: root.fitting
        PixelButton {
            required property string modelData
            required property int index
            objectName: "suggested." + index
            implicitHeight: 30
            topInset: 0
            bottomInset: 0
            topPadding: 0
            bottomPadding: 0
            font.pixelSize: 13
            contentItem: Label { textFormat: Text.PlainText; text: modelData; font: parent.font; verticalAlignment: Text.AlignVCenter }
            onClicked: root.picked(modelData)
        }
    }
}
