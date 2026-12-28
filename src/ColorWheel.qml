import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Hue round the wheel, strength out from the middle, brightness on the bar.
// Drawn in blocks, like the rest of the pictures here.
RowLayout {
    id: root

    property color value: "white"
    signal picked(color value)

    // Kept apart from value: gray has no hue, and black no strength either, and
    // the marker shouldn't jump on the way through them.
    property real hue: 0
    property real strength: 0
    property real bright: 1

    function take() {
        const mine = Qt.hsva(hue, strength, bright, 1)
        if (Qt.colorEqual(mine, value)) return
        if (value.hsvHue >= 0 && value.hsvSaturation > 0) hue = value.hsvHue
        if (value.hsvValue > 0) strength = value.hsvSaturation
        bright = value.hsvValue
    }
    function send() { picked(Qt.hsva(hue, strength, bright, 1)) }

    onValueChanged: take()
    Component.onCompleted: take()
    onBrightChanged: disk.requestPaint()
    spacing: 20

    Canvas {
        id: disk
        objectName: "disk"
        readonly property int block: 6
        readonly property real middle: width / 2
        Layout.preferredWidth: 216
        Layout.preferredHeight: 216
        onPaint: {
            const ctx = getContext("2d"), n = width / block
            ctx.reset()
            for (let y = 0; y < n; ++y)
                for (let x = 0; x < n; ++x) {
                    const dx = (x + 0.5) * block - middle, dy = (y + 0.5) * block - middle, far = Math.hypot(dx, dy) / middle
                    if (far > 1) continue
                    ctx.fillStyle = Qt.hsva((Math.atan2(-dy, dx) / (2 * Math.PI) + 1) % 1, far, root.bright, 1)
                    ctx.fillRect(x * block, y * block, block, block)
                }
        }
        Rectangle {
            x: disk.middle + Math.cos(root.hue * 2 * Math.PI) * root.strength * disk.middle - width / 2
            y: disk.middle - Math.sin(root.hue * 2 * Math.PI) * root.strength * disk.middle - height / 2
            width: 16
            height: 16
            color: Qt.hsva(root.hue, root.strength, root.bright, 1)
            border.color: root.bright > 0.5 ? "black" : "white"
            border.width: 2
        }
        MouseArea {
            anchors.fill: parent
            preventStealing: true
            cursorShape: Qt.CrossCursor
            function move(mouse) {
                const dx = mouse.x - disk.middle, dy = mouse.y - disk.middle
                root.hue = (Math.atan2(-dy, dx) / (2 * Math.PI) + 1) % 1
                root.strength = Math.min(1, Math.hypot(dx, dy) / disk.middle)
                root.send()
            }
            onPressed: mouse => move(mouse)
            onPositionChanged: mouse => move(mouse)
        }
    }
    Rectangle {
        id: bar
        objectName: "bright"
        Layout.preferredWidth: 24
        Layout.preferredHeight: 216
        border.color: Qt.alpha(theme.foreground, 0.3)
        gradient: Gradient {
            GradientStop { position: 0; color: Qt.hsva(root.hue, root.strength, 1, 1) }
            GradientStop { position: 1; color: "black" }
        }
        Rectangle {
            x: -4
            y: (1 - root.bright) * bar.height - height / 2
            width: parent.width + 8
            height: 6
            color: theme.foreground
            border.color: theme.background
        }
        MouseArea {
            anchors.fill: parent
            preventStealing: true
            cursorShape: Qt.SizeVerCursor
            function move(mouse) {
                root.bright = 1 - Math.max(0, Math.min(1, mouse.y / height))
                root.send()
            }
            onPressed: mouse => move(mouse)
            onPositionChanged: mouse => move(mouse)
        }
    }
}
