import QtQuick
import "Sky.mjs" as Sky

// Where a meteor shower seems to come from: a box of lights running round that
// patch of sky, and now and then a streak away from it. How often is for show.
Item {
    id: root

    required property var dome
    // { key, at: { up, way }, strength } as from the page.
    required property var shower
    readonly property real half: 9
    property real phase: 0
    // Skip the chase when even the corners are outside the view.
    readonly property real distance: Sky.apart(shower.at, { way: dome.heading, up: dome.up })
    readonly property real radius: 360 / Math.PI * Math.atan(Math.hypot(width, height) / (2 * dome.lens.size))
    readonly property bool nearby: visible && win.foreground && distance < radius + 18

    // The box, walked round: `t` from 0 to 1.
    function corner(t) {
        const s = t * 4 % 4, k = s % 1 * 2 - 1, p = s < 1 ? [k, 1] : s < 2 ? [1, -k] : s < 3 ? [-k, -1] : [-1, k]
        const up = Math.max(-89, Math.min(89, shower.at.up + p[1] * half))
        return dome.lens.see(Sky.vector(up, shower.at.way + p[0] * half / Math.max(0.15, Math.cos(up * Math.PI / 180))))
    }

    NumberAnimation on phase {
        running: root.nearby
        from: 0
        to: 1
        duration: 5200
        loops: Animation.Infinite
    }

    Repeater {
        model: root.distance < root.radius + 18 ? 56 : 0
        Rectangle {
            required property int index
            readonly property var spot: root.corner(index / 56)
            // Two bright runs chase each other; the corners stay lit.
            readonly property real run: 1 - ((index / 56 * 2 - root.phase * 2 + 4) % 1)
            readonly property bool angle: index % 14 === 0 || index % 14 === 1 || index % 14 === 13
            visible: !!spot
            x: spot ? Math.round(spot.x / 2) * 2 - width / 2 : 0
            y: spot ? Math.round(spot.y / 2) * 2 - height / 2 : 0
            width: angle ? 4 : 2
            height: width
            color: run < 0.2 ? "#fff4d8" : "#f0c878"
            opacity: (shower.at.up < 0 ? 0.3 : 1) * Math.max(angle ? 0.7 : 0.18, 1 - run * 2.2)
        }
    }

    // Streaks of pixels, brightest in front.
    Repeater {
        model: 3
        Item {
            id: meteor
            required property int index
            property real t: 0
            property var from: [0, 0, 1]
            property var to: [0, 0, 1]
            function aim() {
                const side = Math.random() * 360, start = 8 + Math.random() * 22, length = 7 + start * 0.45
                from = Sky.beside(root.shower.at, side, start)
                to = Sky.beside(root.shower.at, side, start + length)
            }
            Repeater {
                model: 14
                Rectangle {
                    required property int index
                    readonly property real at: meteor.t * 1.4 - index * 0.03
                    readonly property var spot: at <= 0 || at >= 1 ? null : root.dome.lens.see(meteor.from.map((a, i) => a + (meteor.to[i] - a) * at))
                    visible: !!spot && meteor.from[2] > 0.03 && meteor.to[2] > 0.03
                    x: spot ? Math.round(spot.x / 2) * 2 : 0
                    y: spot ? Math.round(spot.y / 2) * 2 : 0
                    width: index < 2 ? 4 : 2
                    height: width
                    color: index < 3 ? "#ffffff" : index < 7 ? "#ffe9b8" : "#9cc4e4"
                    opacity: (1 - index / 14) * Math.min(1, (1 - at) * 4)
                }
            }
            SequentialAnimation {
                running: root.visible && win.foreground && root.distance < root.radius + 53 && root.shower.at.up > -5
                loops: Animation.Infinite
                PauseAnimation { duration: 700 + meteor.index * 1700 + (1 - root.shower.strength) * 2600 }
                ScriptAction { script: meteor.aim() }
                NumberAnimation { target: meteor; property: "t"; from: 0; to: 1; duration: 850 }
                PropertyAction { target: meteor; property: "t"; value: 0 }
            }
        }
    }
}
