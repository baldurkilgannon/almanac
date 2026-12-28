import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Flickable {
    id: root

    readonly property var about: backend.plugins.horoscope
    readonly property var settings: about.settings

    contentHeight: column.implicitHeight + 56
    boundsBehavior: Flickable.StopAtBounds
    ScrollBar.vertical: ScrollBar {}

    function knows(key) { return about.onBar && about.supports.indexOf(key) !== -1 }

    ColumnLayout {
        id: column
        x: 28
        y: 28
        width: root.width - 56
        spacing: 24

        Label { text: qsTr("Horoscope"); font.pixelSize: 28 }
        Notice { plugin: "horoscope"; pluginName: qsTr("Horoscope"); needs: ["opensOn", "wheelColors", "lines", "reasons"] }

        SampleWheel {
            objectName: "wheel"
            Layout.alignment: Qt.AlignHCenter
            Layout.preferredWidth: 230
            Layout.preferredHeight: 230
            elementColors: root.settings.wheelColors === "elements"
            lines: root.settings.lines !== false
        }
        Setting {
            name: qsTr("Wheel colors")
            about: qsTr("By element gives fire, earth, air and water signs a color each")
            enabled: root.knows("wheelColors")
            Choice {
                objectName: "wheelColors"
                options: [{ value: "plain", label: qsTr("Plain") }, { value: "elements", label: qsTr("By element") }]
                value: root.settings.wheelColors || "plain"
                onChosen: value => backend.set("horoscope", "wheelColors", value)
            }
        }
        Setting {
            name: qsTr("Lines between planets")
            about: qsTr("Which planets help each other and which pull apart")
            enabled: root.knows("lines")
            Switch {
                objectName: "lines"
                checked: root.settings.lines !== false
                onToggled: {
                    backend.set("horoscope", "lines", checked)
                    checked = Qt.binding(() => root.settings.lines !== false)
                }
            }
        }
        Setting {
            name: qsTr("Show the reasons")
            about: qsTr("Say which planets each part of the daily reading comes from")
            enabled: root.knows("reasons")
            Switch {
                objectName: "reasons"
                checked: root.settings.reasons !== false
                onToggled: {
                    backend.set("horoscope", "reasons", checked)
                    checked = Qt.binding(() => root.settings.reasons !== false)
                }
            }
        }
        Setting {
            name: qsTr("Open on")
            enabled: root.knows("opensOn")
            Choice {
                objectName: "opensOn"
                options: [{ value: "today", label: qsTr("Today") }, { value: "chart", label: qsTr("Chart") }, { value: "meaning", label: qsTr("Meaning") }]
                value: root.settings.opensOn || "today"
                onChosen: value => backend.set("horoscope", "opensOn", value)
            }
        }
    }
}
