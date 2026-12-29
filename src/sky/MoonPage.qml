import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "Moon.js" as Moon

// Tonight's Moon, the tides it pulls, and the bar plugin's one setting.
Flickable {
    id: root

    readonly property real now: win.minute
    readonly property bool typing: tide.typing
    readonly property bool placed: !!weather.place.name
    function date(ms) { return translator.language ? new Date(ms).toLocaleString(Qt.locale(), "d MMMM") : "" }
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

        Title { text: qsTr("Moon") }
        Daylight { id: light; now: root.now }

        // As it is now, lit on the side the hemisphere sees it.
        Canvas {
            id: moon
            objectName: "moon"
            Layout.alignment: Qt.AlignHCenter
            Layout.preferredWidth: 180
            Layout.preferredHeight: 180
            readonly property bool south: root.south
            readonly property real phase: Moon.phase(root.now)
            onPhaseChanged: requestPaint()
            readonly property color ink: theme.foreground
            onSouthChanged: requestPaint()
            onInkChanged: requestPaint()
            onPaint: {
                const ctx = getContext("2d")
                ctx.reset()
                const c = width / 2, r = c - 4
                ctx.translate(c, c)
                // Waning is waxing in the mirror.
                const grown = Math.min(phase, 1 - phase), edge = Math.cos(2 * Math.PI * grown)
                ctx.scale(south !== phase > 0.5 ? -1 : 1, 1)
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
                    ctx.lineTo(Math.cos(a) * r * edge, Math.sin(a) * r)
                }
                ctx.fill()
            }
        }
        GridLayout {
            Layout.fillWidth: true
            Layout.maximumWidth: 820
            columns: root.width > 640 ? 3 : 2
            columnSpacing: 18
            rowSpacing: 14
            Repeater {
                model: {
                    const list = [[qsTr("Phase"), glossary.entry(Moon.nameKey(win.minute).slice(6)).name + ", " + qsTr("%1%").arg(Math.round(Moon.illumination(root.now) * 100).toLocaleString(Qt.locale(), "f", 0))],
                        [qsTr("Next full moon"), root.date(Moon.next(2, root.now))], [qsTr("Next new moon"), root.date(Moon.next(0, root.now))]]
                    if (root.placed) list.push([qsTr("Moonrise"), light.clock(light.sun.moonrise)], [qsTr("Highest"), light.clock(light.sun.over)], [qsTr("Moonset"), light.clock(light.sun.moonset)])
                    return list
                }
                ColumnLayout {
                    id: fact
                    required property var modelData
                    Layout.fillWidth: true
                    Layout.preferredWidth: 1
                    spacing: 2
                    Label { text: fact.modelData[0]; font.pixelSize: 12; opacity: 0.65 }
                    Label { Layout.fillWidth: true; horizontalAlignment: Text.AlignLeft; wrapMode: Text.Wrap; text: fact.modelData[1] }
                }
            }
        }
        TidePanel { id: tide; objectName: "tidePanel"; Layout.fillWidth: true }
        Label {
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignLeft
            wrapMode: Text.Wrap
            opacity: 0.75
            text: qsTr("Around new and full moon the Sun and Moon pull together: highs are higher and lows lower, the spring tides. Around the quarters the range is smallest, the neap tides.")
        }
        Title { visible: backend.omarchy; text: qsTr("On the bar"); small: true }
        Notice { plugin: "moon"; pluginName: qsTr("Moon"); needs: ["hemisphere"] }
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
