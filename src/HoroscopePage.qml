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

        Title { text: qsTr("Horoscope") }
        Notice { plugin: "horoscope"; pluginName: qsTr("Horoscope"); needs: ["opensOn", "wheelColors", "lines", "reasons"] }

        DayReading { Layout.fillWidth: true; Layout.maximumWidth: 720; now: win.minute }
        PixelButton { objectName: "toChart"; visible: charts.people.some(p => p.you && p.complete); text: qsTr("Your birth chart"); onClicked: win.go("charts") }
        Setting {
            name: qsTr("Show the reasons")
            about: qsTr("Say which planets each part of the daily reading comes from")
            enabled: root.knows("reasons")
            PixelSwitch {
                objectName: "reasons"
                checked: root.settings.reasons !== false
                onToggled: {
                    backend.set("horoscope", "reasons", checked)
                    checked = Qt.binding(() => root.settings.reasons !== false)
                }
            }
        }
        SampleWheel {
            objectName: "wheel"
            visible: backend.omarchy
            Layout.alignment: Qt.AlignHCenter
            Layout.preferredWidth: 230
            Layout.preferredHeight: 230
            elementColors: root.settings.wheelColors === "elements"
            lines: root.settings.lines !== false
        }
        Setting {
            name: qsTr("Wheel colors")
            visible: backend.omarchy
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
            visible: backend.omarchy
            about: qsTr("Which planets help each other and which pull apart")
            enabled: root.knows("lines")
            PixelSwitch {
                objectName: "lines"
                checked: root.settings.lines !== false
                onToggled: {
                    backend.set("horoscope", "lines", checked)
                    checked = Qt.binding(() => root.settings.lines !== false)
                }
            }
        }
        Setting {
            name: qsTr("Open on")
            visible: backend.omarchy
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
