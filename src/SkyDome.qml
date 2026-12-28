import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts
import "Sky.mjs" as Sky
import "SkyData.js" as Data

// The sky from inside: you stand in the middle of the sphere and look out at
// it. Directions are azimuths, clockwise from true north, and heights are
// degrees above the horizon.
Item {
    id: root
    clip: true

    // The page: its time, place, bodies, colors and words.
    required property var sky
    // Which way you look, how high, and how many degrees fit across.
    property real way: sky.placed && sky.place.latitude < 0 ? 0 : 180
    property real up: 28
    property real field: 100
    readonly property real heading: (way % 360 + 360) % 360
    readonly property var lens: Sky.lens(heading, up, field, width, height)
    // What is being pointed out, { tell, what }, and where it stands now.
    property var target: null
    readonly property var targetAt: target && sky.seer && sky.shown ? sky.stands(target, sky.shown) : null
    // Keeps the target in the middle as the hours pass, until you look away.
    property bool following: false
    readonly property var away: targetAt ? ({ across: turnTo(targetAt.way), up: targetAt.up - up, apart: Sky.apart(targetAt, { way: heading, up: up }) }) : null

    readonly property color accent: Qt.colorEqual(theme.accentForeground, "white") ? Qt.tint(theme.accent, "#88ffffff") : theme.accent
    readonly property real widest: 220
    readonly property real closest: 12

    function turnTo(direction) { return ((direction - heading) % 360 + 540) % 360 - 180 }
    function bearing(direction) { return String(Math.round(direction) % 360).padStart(3, "0") + "°" }
    function height_(degrees) { return Math.round(degrees).toLocaleString(Qt.locale(), "f", 0) + "°" }
    function clampUp(degrees) { return Math.max(-60, Math.min(90, degrees)) }

    function aimAt(direction, high) {
        turning.stop()
        turnWay.to = way + turnTo(direction)
        turnUp.to = clampUp(high)
        turning.start()
    }
    function face(direction) { following = false; aimAt(direction, 28) }
    function nudge(across, high) {
        if (turning.running) turning.complete()
        following = false
        way = heading + across * field / 10
        up = clampUp(up + high * field / 10)
    }
    function zoom(by) { field = Math.max(closest, Math.min(widest, field * by)) }
    function aim(found) {
        following = false
        target = found
        following = true
        if (targetAt) aimAt(targetAt.way, targetAt.up)
    }
    function release() { target = null; following = false }

    onTargetAtChanged: if (following && targetAt && !turning.running) { way = targetAt.way; up = clampUp(targetAt.up) }

    readonly property bool movingAllowed: visible && win.foreground
    onMovingAllowedChanged: if (!movingAllowed && turning.running) turning.complete()

    ParallelAnimation {
        id: turning
        NumberAnimation { id: turnWay; target: root; property: "way"; duration: 600; easing.type: Easing.InOutCubic }
        NumberAnimation { id: turnUp; target: root; property: "up"; duration: 600; easing.type: Easing.InOutCubic }
        // The target may have moved on while the view was on its way.
        onFinished: if (root.following && root.targetAt) { root.way = root.targetAt.way; root.up = root.clampUp(root.targetAt.up) }
    }

    // Turning the view leaves the stars in the same places over the town.
    readonly property var stars: {
        const list = []
        if (!visible || !sky.seer || !sky.shown) return list
        const turn = Sky.pointer(sky.shown, sky.seer)
        for (let i = 0; i < Data.STARS.length; i += 4) {
            const at = Sky.apparent(turn(Data.STARS[i], Data.STARS[i + 1]))
            list.push(Sky.vector(at.up, at.way))
        }
        return list
    }
    readonly property real rise: targetAt && targetAt.up < 0 ? sky.risesAt(target) : 0

    Canvas {
        id: canvas
        objectName: "dome"
        anchors.fill: parent
        readonly property var ready: visible && win.foreground && [root.lens, root.stars, root.sky.shown, root.sky.seer, root.sky.names, root.sky.showers, root.target, win.font.family, root.sky.letters, gaze.width, gaze.height, panel.height, map.width, root.accent]
        // What was drawn where, for the mouse, as on the round chart.
        property var spots: []
        onReadyChanged: if (ready) requestPaint()
        onPaint: {
            const ctx = getContext("2d"), sky = root.sky, lens = root.lens, w = width, h = height, found = [], labels = []
            ctx.reset()
            if (!root.stars.length || w < 10 || h < 10) return
            const turn = Sky.pointer(sky.shown, sky.seer), light = sky.light, family = "px '" + win.font.family + "'"
            const inside = (p, by) => p && p.x > -by && p.x < w + by && p.y > -by && p.y < h + by
            const trail = points => {
                ctx.beginPath()
                let last = null
                for (const p of points) {
                    // Nothing right across the back of the sphere.
                    if (p && last && Math.abs(p.x - last.x) + Math.abs(p.y - last.y) < 4 * w) ctx.lineTo(p.x, p.y)
                    else if (p) ctx.moveTo(p.x, p.y)
                    last = p
                }
            }
            const step = root.field > 70 ? 30 : root.field > 30 ? 15 : 5
            const ring = high => { const list = []; for (let a = -180; a <= 180; a += 4) list.push(lens.see(Sky.vector(high, root.heading + a))); return list }

            // The ground, then the sky cut out of it along the horizon.
            const edge = Sky.horizon(lens, root.up, h), air = sky.air
            ctx.beginPath()
            if (edge.radius) ctx.arc(w / 2, edge.y, edge.radius, 0, 2 * Math.PI)
            else ctx.rect(-2, -2, w + 4, edge.y + 2)
            // Fade towards the horizon along radii of its projected circle.
            const pale = Qt.rgba(air.r + 0.065, air.g + 0.08, air.b + 0.11, 1)
            let glow
            if (!edge.radius) {
                glow = ctx.createLinearGradient(0, edge.y - 90, 0, edge.y)
                glow.addColorStop(0, air)
                glow.addColorStop(1, pale)
            } else {
                const y = edge.y, r = edge.radius
                const end = edge.sky ? r : r + 90
                glow = ctx.createRadialGradient(w / 2, y, 0, w / 2, y, end)
                glow.addColorStop(Math.max(0, 1 - 90 / end), edge.sky ? air : pale)
                glow.addColorStop(1, edge.sky ? pale : air)
            }
            const ground = Qt.rgba(0.045 + 0.10 * light, 0.055 + 0.12 * light, 0.05 + 0.07 * light, 1)
            ctx.fillStyle = edge.sky ? ground : glow
            ctx.fillRect(0, 0, w, h)
            ctx.fillStyle = edge.sky ? glow : ground
            ctx.fill()

            ctx.strokeStyle = "rgba(170,195,230,0.7)"
            ctx.lineWidth = 1.5
            ctx.stroke()
            ctx.lineWidth = 1

            // The halftone of low air: dots that swell towards the horizon, warm on
            // the side where the Sun is just under it.
            const apart_ = Math.max(0.35, root.field / 75), around = Math.round(360 / apart_), sun = sky.bodies[0], dusk = Math.max(0, 1 - Math.abs(sky.sunUp + 4) / 14)
            for (let row = 0; row < 13; row++) {
                const size = Math.max(1, Math.round((1 - row / 13) * Math.min(6, apart_ / lens.degrees * 0.62)))
                for (let k = 0; k < around; k++) {
                    const a = (k + row % 2 / 2) * apart_
                    if (Math.abs(root.turnTo(a)) > root.field * 0.75 + 10 && root.up < 45) continue
                    const p = lens.see(Sky.vector((row + 0.4) * apart_, a))
                    if (!inside(p, 4)) continue
                    const warm = dusk * Math.max(0, 1 - Math.abs((a - sun.way + 540) % 360 - 180) / 75)
                    ctx.fillStyle = Qt.rgba(0.28 + 0.62 * warm + 0.2 * light, 0.38 + 0.2 * warm + 0.2 * light, 0.58 - 0.2 * warm + 0.2 * light, 0.16 + 0.34 * warm)
                    ctx.fillRect(Math.round(p.x), Math.round(p.y), size, size)
                }
            }

            // The grid of directions and heights.
            for (let high = -90 + step; high < 90; high += step) {
                if (high === 0) continue
                ctx.strokeStyle = high < 0 ? "rgba(140,170,215,0.08)" : "rgba(140,170,215,0.2)"
                trail(ring(high))
                ctx.stroke()
                const p = lens.see(Sky.vector(high, root.heading))
                if (high > 0 && inside(p, -30)) labels.push({ x: p.x + 5, y: p.y - 4, text: root.height_(high), color: "rgba(150,180,225,0.65)", size: 11 })
            }
            for (let a = 0; a < 360; a += step) {
                for (const part of [[0, 90], [-90, 0]]) {
                    const list = []
                    // All lines would crowd together overhead, so only four go all the way.
                    for (let high = part[0]; high <= (a % 90 || part[1] === 0 ? Math.min(part[1], 90 - step / 2) : 90); high += 3) list.push(lens.see(Sky.vector(high, a)))
                    ctx.strokeStyle = part[0] < 0 ? "rgba(140,170,215,0.08)" : a % 180 === 0 ? "rgba(140,170,215,0.38)" : "rgba(140,170,215,0.2)"
                    trail(list)
                    ctx.stroke()
                }
            }
            const zenith = lens.see([0, 0, 1])
            if (inside(zenith, 0)) {
                ctx.strokeStyle = "rgba(170,195,230,0.8)"
                ctx.strokeRect(Math.round(zenith.x) - 3.5, Math.round(zenith.y) - 3.5, 7, 7)
                labels.push({ x: zenith.x + 9, y: zenith.y + 4, text: qsTr("Straight up"), color: "rgba(170,195,230,0.8)", size: 11 })
            }

            // Constellations; what is under the horizon only shimmers through.
            for (const one of Data.CONSTELLATIONS) {
                let sum = [0, 0, 0]
                for (const line of one.lines) {
                    let last = null, before = false
                    for (let i = 0; i < line.length; i += 2) {
                        const at = Sky.apparent(turn(line[i], line[i + 1])), p = lens.see(Sky.vector(at.up, at.way))
                        if (p && last && (inside(p, 60) || inside(last, 60)) && Math.abs(p.x - last.x) + Math.abs(p.y - last.y) < 2 * w) {
                            ctx.strokeStyle = at.up > 0 && before ? "rgba(130,165,215,0.5)" : "rgba(130,165,215,0.1)"
                            ctx.beginPath()
                            ctx.moveTo(last.x, last.y)
                            ctx.lineTo(p.x, p.y)
                            ctx.stroke()
                        }
                        if (inside(p, 0) && at.up > 0) sum = [sum[0] + p.x, sum[1] + p.y, sum[2] + 1]
                        last = p
                        before = at.up > 0
                    }
                }
                if (sum[2] < 2) continue
                const x = sum[0] / sum[2], y = sum[1] / sum[2]
                found.push({ x: x, y: y, reach: 30, tell: "constellation", what: one })
                if (sky.names && one.rank < (root.field > 130 ? 2 : root.field > 60 ? 3 : 4)) labels.push({ x: x, y: y, text: one.name, color: "rgba(150,180,225,0.8)", size: 12, middle: true })
            }

            const stars = root.stars, closer = root.field < 40 ? 1.5 : root.field < 75 ? 1.25 : 1
            for (let i = 0; i < Data.STARS.length; i += 4) {
                const magnitude = Data.STARS[i + 2]
                if (magnitude > 5 - 6 * light) break
                const v = stars[i / 4]
                if (v[2] < 0 && magnitude > 2.5) continue
                const p = lens.see(v)
                if (!inside(p, 4)) continue
                const size = Math.round(sky.starSize(magnitude) * closer)
                ctx.fillStyle = sky.starTint(Data.STARS[i + 3])
                ctx.globalAlpha = v[2] < 0 ? 0.18 : magnitude < 3 ? 1 : 0.75
                ctx.fillRect(Math.round(p.x - size / 2), Math.round(p.y - size / 2), size, size)
            }
            ctx.globalAlpha = 1
            for (const star of Data.NAMED) {
                const i = star[0] * 4, v = stars[i / 4], p = lens.see(v)
                if (Data.STARS[i + 2] > 5 - 6 * light || v[2] < 0 || !inside(p, 0)) continue
                const at = Sky.towards(v)
                found.push({ x: p.x, y: p.y, reach: 10, tell: "star", what: star, up: at.up, way: at.way })
                if (sky.names && light < 0.8 && Data.STARS[i + 2] < (root.field > 130 ? 0.6 : root.field > 60 ? 1.6 : 3)) labels.unshift({ x: p.x + 7, y: p.y - 5, text: star[1], color: "rgba(240,240,250,0.9)", size: 12 })
            }
            // Pines along the horizon, always the same ones, in front of the lowest stars.
            ctx.fillStyle = Qt.rgba(0.02 + 0.07 * light, 0.035 + 0.13 * light, 0.045 + 0.08 * light, 1)
            for (let k = 0; k < 300; k++) {
                const a = k * 1.2, noise = Math.abs(Math.sin(k * 12.9898) * 43758.5453) % 1, high = 0.9 + noise * noise * 2.6 * (0.6 + 0.4 * Math.sin(k / 9))
                const foot = lens.see(Sky.vector(-0.3, a))
                if (!inside(foot, 80)) continue
                ctx.beginPath()
                ctx.moveTo(foot.x, foot.y)
                for (const q of [[-0.8, -0.3], [-0.8, 0.1], [-0.35, 0.4], [-0.55, 0.42], [-0.2, 0.72], [-0.32, 0.74], [0, 1], [0.32, 0.74], [0.2, 0.72], [0.55, 0.42], [0.35, 0.4], [0.8, 0.1], [0.8, -0.3]]) {
                    const p = lens.see(Sky.vector(q[1] < 0 ? q[1] : q[1] * high, a + q[0]))
                    if (p) ctx.lineTo(p.x, p.y)
                }
                ctx.closePath()
                ctx.fill()
            }
            for (const shower of sky.showers) {
                const p = lens.see(Sky.vector(shower.at.up, shower.at.way))
                if (light > 0.6 || !inside(p, 0)) continue
                found.push({ x: p.x, y: p.y, reach: Math.min(90, 7 / lens.degrees), tell: "shower", what: shower })
                labels.unshift({ x: p.x, y: p.y + 4, text: sky.nameOf({ tell: "shower", what: shower }), color: "#f0c878", size: 13, middle: true })
            }
            for (const body of sky.bodies.slice().reverse()) {
                const p = lens.see(Sky.vector(body.up, body.way))
                if (!inside(p, 10)) continue
                const size = body.body === "Sun" || body.body === "Moon" ? 20 : 9
                ctx.globalAlpha = body.up < 0 ? 0.35 : 1
                sky.pixelDisk(ctx, p, size, sky.colors[body.body])
                ctx.globalAlpha = 1
                found.push({ x: p.x, y: p.y, reach: 16, tell: "body", what: body })
                labels.unshift({ x: p.x + size / 2 + 5, y: p.y + 4, text: sky.bodyName(body.body), offset: size + 10, color: Qt.alpha(sky.colors[body.body], body.up < 0 ? 0.5 : 1), size: 13 })
            }

            // The compass points stand on the horizon.
            for (let i = 0; i < 8; i++) {
                const p = lens.see(Sky.vector(0, i * 45))
                if (inside(p, 20)) labels.unshift({ x: p.x, y: p.y + (i % 2 ? 18 : 24), text: sky.letters[i], color: i % 2 ? "rgba(200,215,240,0.8)" : String(root.accent), size: i % 2 ? 13 : 20, middle: true })
            }
            // Those that matter most come first; the rest find room or stay away.
            const strip = 40, side = 34
            const bounds = item => [item.x, item.y, item.x + item.width, item.y + item.height]
            const taken = [bounds(gaze)]
            if (map.visible) taken.push(bounds(map))
            if (root.targetAt) taken.push(bounds(panel))
            for (const label of labels) {
                ctx.font = label.size + family
                const long = ctx.measureText(label.text).width
                let left = label.middle ? label.x - long / 2 : label.x
                if (label.offset && left + long + 3 > w - side) left -= long + label.offset
                const box = [left - 3, label.y - label.size, left + long + 3, label.y + 4]
                if (box[0] < 0 || box[1] < strip || box[2] > w - side || box[3] > h) continue
                if (taken.some(b => b[0] < box[2] && b[2] > box[0] && b[1] < box[3] && b[3] > box[1])) continue
                taken.push(box)
                ctx.fillStyle = label.color
                ctx.fillText(label.text, left, label.y)
            }

            if (root.targetAt) {
                const p = lens.see(Sky.vector(root.targetAt.up, root.targetAt.way))
                ctx.strokeStyle = root.accent
                ctx.fillStyle = root.accent
                ctx.lineWidth = 2
                if (inside(p, -20)) {
                    const r = 17
                    for (const c of [[-1, -1], [1, -1], [1, 1], [-1, 1]]) {
                        ctx.beginPath()
                        ctx.moveTo(p.x + c[0] * r, p.y + c[1] * (r - 7))
                        ctx.lineTo(p.x + c[0] * r, p.y + c[1] * r)
                        ctx.lineTo(p.x + c[0] * (r - 7), p.y + c[1] * r)
                        ctx.stroke()
                    }
                } else {
                    // An arrow round the middle, the way to turn.
                    const a = Math.atan2(-root.away.up, root.away.across), r = Math.min(w, h) * 0.3
                    ctx.save()
                    ctx.translate(w / 2 + Math.cos(a) * r, h / 2 + Math.sin(a) * r)
                    ctx.rotate(a)
                    ctx.beginPath()
                    ctx.moveTo(14, 0)
                    ctx.lineTo(-8, -10)
                    ctx.lineTo(-2, 0)
                    ctx.lineTo(-8, 10)
                    ctx.closePath()
                    ctx.fill()
                    ctx.restore()
                }
            }
            // The middle of the view, which the figures at the top speak of.
            ctx.strokeStyle = "rgba(255,255,255,0.45)"
            ctx.lineWidth = 1
            const cx = Math.round(w / 2) + 0.5, cy = Math.round(h / 2) + 0.5
            for (const d of [[1, 0], [-1, 0], [0, 1], [0, -1]]) {
                ctx.beginPath()
                ctx.moveTo(cx + d[0] * 5, cy + d[1] * 5)
                ctx.lineTo(cx + d[0] * 11, cy + d[1] * 11)
                ctx.stroke()
            }

            // The compass along the top and the heights down the right.
            const per = w / Math.max(60, Math.min(180, root.field))
            ctx.fillStyle = "rgba(4,7,14,0.72)"
            ctx.fillRect(0, 0, w, strip)
            ctx.textAlign = "center"
            for (let a = Math.ceil((root.heading - w / 2 / per) / 5) * 5; a <= root.heading + w / 2 / per; a += 5) {
                const x = Math.round(w / 2 + (a - root.heading) * per) + 0.5, d = (a % 360 + 360) % 360, named = d % 45 === 0
                ctx.strokeStyle = named ? root.accent : "rgba(200,215,240,0.45)"
                ctx.beginPath()
                ctx.moveTo(x, strip)
                ctx.lineTo(x, strip - (d % 15 ? 5 : 10))
                ctx.stroke()
                if (d % 15) continue
                ctx.fillStyle = named ? root.accent : "rgba(200,215,240,0.75)"
                ctx.font = (named ? 15 : 11) + family
                ctx.fillText(named ? sky.letters[d / 45] : root.bearing(d), x, strip - 16)
            }
            const tall = h / Math.max(40, Math.min(120, root.field * h / w))
            ctx.fillStyle = "rgba(4,7,14,0.5)"
            ctx.fillRect(w - side, strip, side, h - strip)
            ctx.textAlign = "right"
            ctx.font = 11 + family
            for (let high = -90; high <= 90; high += 5) {
                const y = Math.round(h / 2 - (high - root.up) * tall) + 0.5
                if (y < strip + 12 || y > h - 6) continue
                ctx.strokeStyle = high === 0 ? root.accent : "rgba(200,215,240,0.45)"
                ctx.beginPath()
                ctx.moveTo(w, y)
                ctx.lineTo(w - (high % 15 ? 4 : 7), y)
                ctx.stroke()
                if (high % 15) continue
                ctx.fillStyle = high === 0 ? root.accent : "rgba(200,215,240,0.75)"
                ctx.fillText(high, w - 10, y + 4)
            }
            ctx.fillStyle = "#ffffff"
            const mark = (x, y, dx, dy) => { ctx.beginPath(); ctx.moveTo(x, y); ctx.lineTo(x + dx - dy, y + dy - dx); ctx.lineTo(x + dx + dy, y + dy + dx); ctx.closePath(); ctx.fill() }
            mark(w / 2, strip - 1, 0, 6)
            mark(w - side, h / 2, -6, 0)
            if (root.targetAt) {
                ctx.fillStyle = root.accent
                mark(Math.max(6, Math.min(w - 6, w / 2 + root.away.across * per)), 7, 0, -6)
            }
            spots = found
        }
    }

    Repeater {
        model: !root.visible || root.sky.light > 0.6 ? 0 : root.sky.showers.length
        MeteorArea {
            required property int index
            objectName: "meteors"
            anchors.fill: parent
            dome: root
            shower: root.sky.showers[index] || ({ at: { up: -90, way: 0 }, strength: 0 })
        }
    }

    MouseArea {
        id: hand
        objectName: "domeHand"
        anchors.fill: parent
        preventStealing: true
        hoverEnabled: root.sky.immersive
        property point last
        property point first
        property bool moved: false
        cursorShape: pressed && moved ? Qt.ClosedHandCursor : Qt.OpenHandCursor
        onPressed: mouse => { turning.stop(); last = first = Qt.point(mouse.x, mouse.y); moved = false }
        // The sky comes along with the hand.
        onPositionChanged: mouse => {
            if (root.sky.immersive && root.movingAllowed) idle.restart()
            if (!pressed) return
            if (!moved && Math.hypot(mouse.x - first.x, mouse.y - first.y) < 5) return
            moved = true
            root.following = false
            root.way = root.heading - (mouse.x - last.x) * root.lens.degrees / Math.max(0.25, Math.cos(root.up * Math.PI / 180))
            root.up = root.clampUp(root.up + (mouse.y - last.y) * root.lens.degrees)
            last = Qt.point(mouse.x, mouse.y)
        }
        onClicked: mouse => {
            if (moved) return
            const near = root.sky.nearest(canvas.spots, mouse.x, mouse.y)
            if (near) root.aim({ tell: near.tell, what: near.what })
            else root.release()
        }
        onWheel: wheel => root.zoom(Math.pow(0.85, wheel.angleDelta.y / 120))
    }

    Label {
        id: gaze
        objectName: "gaze"
        anchors.horizontalCenter: parent.horizontalCenter
        y: 46
        padding: 5
        color: "#ffffff"
        background: Panel { color: "#b004070e"; glow: "#b00a1220"; edge: "#66aac3e6" }
        text: qsTr("Facing %1 %2, %3 up").arg(root.bearing(root.heading)).arg(root.sky.letters[Math.round(root.heading / 45) % 8]).arg(root.height_(root.up))
    }

    // What has been picked: where it stands, and how to turn to it.
    Panel {
        id: panel
        objectName: "target"
        visible: !!root.targetAt
        anchors.left: parent.left
        anchors.bottom: parent.bottom
        anchors.margins: 12
        anchors.bottomMargin: tools.visible ? tools.height + 24 : 12
        width: Math.min(310, root.width - (map.visible ? map.width : 0) - 70)
        height: card.implicitHeight + 20
        color: "#e004070e"
        glow: "#e00a1220"
        edge: root.accent
        MouseArea { anchors.fill: parent }
        ColumnLayout {
            id: card
            x: 12
            y: 10
            width: parent.width - 24
            spacing: 4
            component Line: Label { Layout.fillWidth: true; color: "#e8ecf6"; wrapMode: Text.Wrap; textFormat: Text.PlainText; horizontalAlignment: Text.AlignLeft }
            Line { objectName: "targetName"; color: root.accent; font.pixelSize: 16; text: root.target ? root.sky.nameOf(root.target) : "" }
            Line { objectName: "targetPlace"; text: root.targetAt ? qsTr("Azimuth %1 %2, altitude %3").arg(root.bearing(root.targetAt.way)).arg(root.sky.letters[Math.round(root.targetAt.way / 45) % 8]).arg(root.height_(root.targetAt.up)) : "" }
            Line {
                objectName: "targetTurn"
                opacity: 0.8
                font.pixelSize: 12
                text: {
                    if (!root.targetAt) return ""
                    if (root.target.tell === "shower") return qsTr("Most of them around %1. They can streak anywhere, but all seem to come from this box. How often you see them here is only for show.").arg(root.sky.day(root.target.what.peak, "d MMMM"))
                    const steps = [], across = Math.round(root.away.across), high = Math.round(root.away.up)
                    if (root.targetAt.up < 0) {
                        steps.push(root.rise ? qsTr("Below the horizon until %1").arg(root.sky.clock(root.rise)) : root.target.tell === "body" ? qsTr("Below the horizon") : qsTr("Never rises here"))
                    }
                    if (root.away.apart > 2) {
                        if (across) steps.push(across > 0 ? qsTr("Turn right %1°").arg(across) : qsTr("Turn left %1°").arg(-across))
                        if (high) steps.push(high > 0 ? qsTr("Look %1° higher").arg(high) : qsTr("Look %1° lower").arg(-high))
                    }
                    return steps.join("\n")
                }
                visible: text !== ""
            }
            Flow {
                Layout.fillWidth: true
                spacing: 4
                component Small: PixelButton { flat: true; topPadding: 4; bottomPadding: 4; leftPadding: 8; rightPadding: 8; Material.foreground: "#e8ecf6" }
                Small { objectName: "targetAbout"; text: qsTr("About it"); onClicked: root.sky.explain(Object.assign({}, root.target, root.targetAt)) }
                Small { visible: root.away !== null && root.away.apart > 2; text: qsTr("Turn to it"); onClicked: root.aim(root.target) }
                Small { objectName: "targetClose"; text: qsTr("Let go"); onClicked: root.release() }
            }
        }
    }

    // The round chart in small, with the part you are looking at outlined.
    // The way you face is at the bottom, so its middle is always overhead.
    Canvas {
        id: map
        objectName: "domeMap"
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.margins: 12
        anchors.rightMargin: 46
        anchors.bottomMargin: tools.visible ? tools.height + 24 : 12
        width: Math.min(150, root.width * 0.28, root.targetAt ? Math.max(0, root.width - 380) : 150)
        visible: width >= 76
        height: width
        readonly property real rim: width / 2 - 13
        readonly property var ready: visible && win.foreground && [root.lens, root.stars, root.targetAt, root.sky.letters, root.accent, width]
        onReadyChanged: if (ready) requestPaint()
        function at(p) {
            const r = Math.min(1.12, (90 - p.up) / 90) * rim, a = (p.way - root.heading) * Math.PI / 180
            return Qt.point(width / 2 + Math.sin(a) * r, width / 2 + Math.cos(a) * r)
        }
        onPaint: {
            if (!visible || !root.stars.length) return
            const ctx = getContext("2d"), c = width / 2, sky = root.sky
            ctx.reset()
            if (!sky.seer || !sky.shown || rim < 5) return
            ctx.fillStyle = "#04070e"
            ctx.beginPath()
            ctx.arc(c, c, c, 0, Math.PI * 2)
            ctx.fill()
            ctx.strokeStyle = "rgba(140,170,215,0.3)"
            for (const r of [1 / 3, 2 / 3, 1]) {
                ctx.beginPath()
                ctx.arc(c, c, rim * r, 0, Math.PI * 2)
                ctx.stroke()
            }
            const dot = (p, size, color) => { if (p.up < 0) return; const s = at(p); ctx.fillStyle = color; ctx.fillRect(Math.round(s.x - size / 2), Math.round(s.y - size / 2), size, size) }
            for (let i = 0; Data.STARS[i + 2] < 2.6 - 6 * sky.light; i += 4) dot(Sky.towards(root.stars[i / 4]), Data.STARS[i + 2] < 1 ? 2 : 1, "#dfe6f6")
            for (const body of sky.bodies) dot(body, body.body === "Sun" || body.body === "Moon" ? 6 : 4, sky.colors[body.body])
            // The edge of the view, walked round.
            ctx.strokeStyle = "rgba(255,255,255,0.8)"
            ctx.beginPath()
            const w = root.width, h = root.height, corners = [[0, 0], [w, 0], [w, h], [0, h], [0, 0]]
            for (let side = 0; side < 4; side++) for (let k = 0; k < 14; k++) {
                const from = corners[side], to = corners[side + 1], s = at(root.lens.aim(from[0] + (to[0] - from[0]) * k / 14, from[1] + (to[1] - from[1]) * k / 14))
                if (side || k) ctx.lineTo(s.x, s.y)
                else ctx.moveTo(s.x, s.y)
            }
            ctx.closePath()
            ctx.stroke()
            if (root.targetAt) dot({ up: Math.max(0, root.targetAt.up), way: root.targetAt.way }, 6, root.accent)
            ctx.textAlign = "center"
            ctx.font = "11px '" + win.font.family + "'"
            for (let i = 0; i < 8; i += 2) {
                const a = (i * 45 - root.heading) * Math.PI / 180
                ctx.fillStyle = i ? "#c8d6f0" : root.accent
                ctx.fillText(sky.letters[i], c + Math.sin(a) * (rim + 7), c + Math.cos(a) * (rim + 7) + 4)
            }
        }
        MouseArea {
            anchors.fill: parent
            cursorShape: Qt.PointingHandCursor
            onClicked: mouse => {
                const x = mouse.x - map.width / 2, y = mouse.y - map.width / 2
                root.following = false
                root.aimAt(root.heading + Math.atan2(x, y) * 180 / Math.PI, 90 - Math.min(90, Math.hypot(x, y) / map.rim * 90))
            }
        }
    }

    Panel { anchors.fill: parent; visible: !root.sky.immersive; color: "transparent"; edge: Qt.alpha(theme.foreground, 0.35) }

    // On the whole screen, the time and the way out come up when the mouse moves.
    Timer { id: idle; interval: 3500; running: root.sky.immersive && root.movingAllowed }
    Panel {
        id: tools
        objectName: "domeTools"
        visible: root.sky.immersive && (idle.running || toolsOver.hovered)
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 12
        width: Math.min(760, root.width - 60)
        height: row.implicitHeight + 16
        color: "#e004070e"
        glow: "#e00a1220"
        edge: "#88aac3e6"
        HoverHandler { id: toolsOver }
        MouseArea { anchors.fill: parent }
        RowLayout {
            id: row
            anchors.fill: parent
            anchors.margins: 8
            spacing: 10
            Label { color: "#e8ecf6"; text: root.sky.shown ? root.sky.day(root.sky.shown, "d MMM") + " " + root.sky.clock(root.sky.shown) : "" }
            PixelSlider {
                Layout.fillWidth: true
                Layout.minimumWidth: 60
                from: root.sky.noon
                to: root.sky.noon + Sky.DAY
                stepSize: 5 * Sky.MINUTE
                value: root.sky.shown
                onMoved: root.sky.shown = value
                Accessible.name: qsTr("Time")
            }
            PixelButton { Material.foreground: "#e8ecf6"; flat: true; text: root.sky.names ? qsTr("Hide names") : qsTr("Show names"); onClicked: root.sky.names = !root.sky.names }
            PixelButton { objectName: "leave"; Material.foreground: "#e8ecf6"; flat: true; text: qsTr("Leave"); onClicked: root.sky.immersive = false }
        }
    }
}
