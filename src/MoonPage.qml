import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Flickable {
    id: root

    readonly property var about: backend.plugins.moon
    readonly property bool south: String(about.settings.hemisphere).toLowerCase() === "south"

    contentHeight: column.implicitHeight + 56
    boundsBehavior: Flickable.StopAtBounds
    ScrollBar.vertical: ScrollBar {}

    ColumnLayout {
        id: column
        x: 28
        y: 28
        width: root.width - 56
        spacing: 24

        Label { text: qsTr("Moon"); font.pixelSize: 28 }
        Notice { plugin: "moon"; pluginName: qsTr("Moon"); needs: ["hemisphere"] }

        // A waxing crescent, lit on the side the hemisphere sees it.
        Canvas {
            id: moon
            objectName: "moon"
            Layout.alignment: Qt.AlignHCenter
            Layout.preferredWidth: 180
            Layout.preferredHeight: 180
            readonly property bool south: root.south
            readonly property color ink: theme.foreground
            onSouthChanged: requestPaint()
            onInkChanged: requestPaint()
            onPaint: {
                const ctx = getContext("2d")
                ctx.reset()
                const c = width / 2, r = c - 4
                ctx.translate(c, c)
                ctx.scale(south ? -1 : 1, 1)
                ctx.fillStyle = Qt.alpha(ink, 0.12)
                ctx.beginPath()
                ctx.arc(0, 0, r, 0, Math.PI * 2)
                ctx.fill()
                ctx.fillStyle = ink
                ctx.beginPath()
                for (let i = 0; i <= 60; ++i) {
                    const a = -Math.PI / 2 + i * Math.PI / 60
                    ctx.lineTo(Math.cos(a) * r, Math.sin(a) * r)
                }
                for (let i = 60; i >= 0; --i) {
                    const a = -Math.PI / 2 + i * Math.PI / 60
                    ctx.lineTo(Math.cos(a) * r * 0.55, Math.sin(a) * r)
                }
                ctx.fill()
            }
        }
        Setting {
            name: qsTr("Hemisphere")
            about: qsTr("The Moon is lit from the other side south of the equator")
            enabled: root.about.onBar
            Choice {
                objectName: "hemisphere"
                options: [{ value: "north", label: qsTr("Northern") }, { value: "south", label: qsTr("Southern") }]
                value: root.south ? "south" : "north"
                onChosen: value => backend.set("moon", "hemisphere", value)
            }
        }
    }
}
