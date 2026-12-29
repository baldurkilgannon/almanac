import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// Finding a town. What is sent where is said before anything is.
ColumnLayout {
    id: root

    readonly property bool typing: field.activeFocus
    signal picked(var place)
    signal cancelled()
    function begin() { field.forceActiveFocus() }
    function pick(place) {
        weather.choose(place)
        field.clear()
        field.focus = false
        picked(place)
    }

    spacing: 12

    component Text_: Label {
        Layout.fillWidth: true
        horizontalAlignment: Text.AlignLeft
        wrapMode: Text.Wrap
    }

    Text_ {
        text: qsTr("Search sends the name to Open-Meteo. Picking a town sends its rounded position to the forecast service and to Open-Meteo for frost dates.")
    }
    RowLayout {
        Layout.fillWidth: true
        spacing: 12
        PixelField {
            id: field
            objectName: "town"
            Layout.fillWidth: true
            Layout.maximumWidth: 360
            maximumLength: 80
            placeholderText: qsTr("Town")
            font.family: win.font.family
            onAccepted: weather.search(text)
            Keys.onEscapePressed: { focus = false; root.cancelled() }
        }
        PixelButton {
            text: qsTr("Search")
            enabled: field.text.trim().length > 1
            onClicked: weather.search(field.text)
        }
        PixelButton {
            readonly property var known: weather.omarchyPlace()
            visible: !!known.name
            text: known.name ? qsTr("Use %1").arg(known.name) : ""
            onClicked: root.pick(known)
        }
        Item { Layout.fillWidth: true }
    }
    Text_ {
        visible: weather.searchFailed
        text: qsTr("Town search failed. Wait a while and try again.")
    }
    Text_ { visible: weather.nothingFound; text: qsTr("No town by that name.") }
    Repeater {
        model: weather.found
        PixelButton {
            id: result
            required property int index
            required property var modelData
            objectName: "found." + index
            flat: true
            contentItem: Label {
                textFormat: Text.PlainText
                text: result.modelData.name + (result.modelData.region ? "  ·  " + result.modelData.region : "")
                verticalAlignment: Text.AlignVCenter
            }
            onClicked: root.pick(modelData)
        }
    }
}
