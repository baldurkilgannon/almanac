import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// The sun's way over the town today, with where it is now.
ColumnLayout {
    id: root

    spacing: 8
    Daylight { id: light; now: win.minute }
    readonly property bool up: light.wall > light.sun.rise && light.wall < light.sun.set

    Title { text: qsTr("Sun"); small: true }
    Label {
        visible: !light.usual
        text: qsTr("The Sun doesn't both rise and set here today.")
    }
    RowLayout {
        visible: light.usual
        Layout.fillWidth: true
        Layout.maximumWidth: 820
        spacing: 16
        component Time: ColumnLayout {
            property string name
            property real at
            property string before
            property string tag
            spacing: 2
            Label { text: name; font.pixelSize: 12; opacity: 0.65 }
            Label { objectName: tag; text: light.clock(at); font.pixelSize: 20 }
            Label { text: before; font.pixelSize: 12; opacity: 0.65 }
        }
        Time { name: qsTr("Sunrise"); tag: "sunrise"; at: light.sun.rise; before: qsTr("First light %1").arg(light.clock(light.sun.dawn)) }
        Item {
            Layout.fillWidth: true
            implicitHeight: 84
            Canvas {
                id: arc
                anchors.fill: parent
                readonly property var ready: visible && win.foreground && [light.wall, light.sun, width, theme.accent, theme.foreground, look.style]
                onReadyChanged: if (ready) requestPaint()
                onPaint: {
                    const ctx = getContext("2d"), pixel = look.style === "pixel", foot = 68, high = 54
                    ctx.reset()
                    const at = part => [12 + part * (width - 24), foot - Math.sin(Math.PI * part) * high]
                    const done = (light.wall - light.sun.rise) / (light.sun.set - light.sun.rise)
                    ctx.fillStyle = Qt.alpha(theme.foreground, 0.3)
                    ctx.fillRect(0, foot, width, pixel ? 3 : 1)
                    for (let k = 0; k <= 60; ++k) {
                        const [x, y] = at(k / 60)
                        ctx.fillStyle = k / 60 <= done ? theme.accent : Qt.alpha(theme.foreground, 0.35)
                        if (pixel) ctx.fillRect(Math.round(x / 3) * 3, Math.round(y / 3) * 3, 3, 3)
                        else { ctx.beginPath(); ctx.arc(x, y, 1.4, 0, 7); ctx.fill() }
                    }
                }
            }
            PixelIcon {
                visible: root.up
                readonly property real part: (light.wall - light.sun.rise) / (light.sun.set - light.sun.rise)
                picture: "weather_sun"
                x: 12 + part * (parent.width - 24) - width / 2
                y: 68 - Math.sin(Math.PI * part) * 54 - height / 2
            }
            Label {
                readonly property int minutes: Math.round((light.sun.set - light.sun.rise) / 60000)
                anchors.horizontalCenter: parent.horizontalCenter
                y: 50
                font.pixelSize: 12
                opacity: 0.75
                visible: parent.width > 250
                text: light.usual ? qsTr("%1 h %2 min of daylight").arg(Math.floor(minutes / 60).toLocaleString(Qt.locale(), "f", 0)).arg((minutes % 60).toLocaleString(Qt.locale(), "f", 0)) : ""
            }
        }
        Time { name: qsTr("Sunset"); tag: "sunset"; at: light.sun.set; before: qsTr("Last light %1").arg(light.clock(light.sun.dusk)) }
    }
}
