import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts
import "Sky.mjs" as Sky
import "SkyData.js" as Data

// The sky over the town, from inside the dome or as a round chart held overhead:
// the middle of the chart is straight up and its rim is the horizon.
Item {
    id: root

    readonly property var place: weather.place
    readonly property bool placed: !!place.name
    readonly property var seer: placed ? Sky.observer(place) : null
    property real now: Date.now()
    // Nights from tonight; a night runs from noon to noon.
    property int night: 0
    readonly property real noon: {
        const d = new Date(now)
        return new Date(d.getFullYear(), d.getMonth(), d.getDate() + night - (d.getHours() < 12 ? 1 : 0), 12).getTime()
    }
    property real shown: 0
    readonly property var times: seer ? Sky.night(noon, seer) : null
    readonly property var planets: seer ? Sky.planets(noon, seer) : []
    readonly property var coming: seer ? Sky.coming(now, seer) : []
    // The direction at the bottom of the chart, the one you are looking in.
    property real facing: placed && place.latitude < 0 ? 0 : 180
    property bool names: true
    readonly property bool dome: look.skyDome
    // The dome over the whole page.
    property bool wide: false
    // The dome on the whole screen. Only the dome: the circle has its page.
    property bool immersive: false
    onDomeChanged: if (!dome) immersive = false
    function immerse() {
        if (!placed) return
        if (!root.dome) look.skyDome = true
        immersive = !immersive
    }
    readonly property var showers: seer && shown ? Sky.showers(shown).map(s => Object.assign(s, { at: stands({ tell: "shower", what: s }, shown) })) : []
    // The night of a shower's peak, once its corner of the sky is well up.
    function showShower(key, ms) {
        now = Date.now()
        night = 0
        night = Math.round((ms - 11 * Sky.HOUR - noon) / Sky.DAY)
        shown = noon + 15 * Sky.HOUR
        const found = Sky.showers(shown).find(s => s.key === key)
        if (found) dome.aim({ tell: "shower", what: found })
    }
    readonly property bool typing: finder.activeFocus
    // How light the sky is, from 0 at night to 1 by day, and its color: black at
    // night, blue as the Sun comes near. Always a sky, on light themes too.
    readonly property real light: Math.max(0, Math.min(1, (sunUp + 14) / 14))
    readonly property color air: Qt.rgba(0.03 + 0.17 * light, 0.05 + 0.29 * light, 0.11 + 0.47 * light, 1)
    readonly property var bodies: seer && shown ? ["Sun", "Moon"].concat(Sky.PLANETS).map(b => Sky.where(b, shown, seer)) : []
    readonly property real sunUp: bodies.length > 0 ? bodies[0].up : -90
    readonly property var colors: ({ Sun: "#ffd860", Moon: "#f2ede0", Mercury: "#b8b0a4", Venus: "#fff6d8", Mars: "#f07850", Jupiter: "#f0d0a0", Saturn: "#e8c468" })
    readonly property var ways: [qsTr("north"), qsTr("northeast"), qsTr("east"), qsTr("southeast"), qsTr("south"), qsTr("southwest"), qsTr("west"), qsTr("northwest")]
    readonly property var letters: [qsTr("N"), qsTr("NE"), qsTr("E"), qsTr("SE"), qsTr("S"), qsTr("SW"), qsTr("W"), qsTr("NW")]

    // What they are, rather than what they are said to mean.
    readonly property var about: ({
        Sun: { wiki: "Sun", text: qsTr("The star we go round, 150 million km away. Its light takes a little over eight minutes to get here. Never look at it through binoculars or a telescope.") },
        Moon: { wiki: "Moon", text: qsTr("About 384,000 km away, and it always keeps the same face towards us. Binoculars are enough to see craters, best along the line between light and dark.") },
        Mercury: { wiki: "Mercury (planet)", text: qsTr("The smallest planet and the nearest to the Sun, so it is only ever seen low down, shortly after sunset or before sunrise.") },
        Venus: { wiki: "Venus", text: qsTr("The brightest thing in the night sky after the Moon. Its clouds reflect most of the sunlight that reaches them. It is always the morning or the evening star, never up at midnight in most places.") },
        Mars: { wiki: "Mars", text: qsTr("Its rusty soil makes it look orange. About every 26 months the Earth passes it, and for some weeks it is far brighter than usual.") },
        Jupiter: { wiki: "Jupiter", text: qsTr("The largest planet. With steady binoculars you can see up to four of its moons as tiny dots in a line, in different places from night to night.") },
        Saturn: { wiki: "Saturn", text: qsTr("The farthest planet that is easy to see without help. A small telescope shows its rings.") }
    })

    function clock(ms) { return translator.language ? new Date(ms).toLocaleTimeString(Qt.locale(), Locale.ShortFormat).replace("\u202f", "\u00a0") : "" }
    function day(ms, format) { return translator.language ? new Date(ms).toLocaleString(Qt.locale(), format) : "" }
    function way(angle) { return ways[Math.round(angle / 45) % 8] }
    function bodyName(body) { return glossary.entry("planet." + body.toLowerCase()).name }
    // Now if it is dark, else once it has got dark tonight.
    function start() {
        now = Date.now()
        night = 0
        if (!seer || !times) {
            immersive = false
            dome.release()
            return
        }
        const dusk = times.dark || times.dusk
        shown = Sky.where("Sun", now, seer).up < -8 ? now : dusk ? dusk + 30 * Sky.MINUTE : noon + 11 * Sky.HOUR
    }
    function another(by) {
        night += by
        shown += by * Sky.DAY
    }
    function shift(hours) { shown = Math.max(noon, Math.min(noon + Sky.DAY, shown + hours * Sky.HOUR)) }
    function starSize(magnitude) { return magnitude < 0.6 ? 5 : magnitude < 1.8 ? 4 : magnitude < 3 ? 3 : magnitude < 4 ? 2 : 1 }
    function starTint(tint) { return tint < 0 ? "#bcd0ff" : tint < 0.5 ? "#f4f6ff" : tint < 1 ? "#fff0d0" : "#ffc890" }
    // A planet is a plus sign of pixels, so it isn't taken for a star.
    function pixelDisk(ctx, spot, size, color) {
        const third = size / 3.5
        ctx.fillStyle = color
        ctx.fillRect(Math.round(spot.x - size / 2), Math.round(spot.y - size / 2 + third), size, Math.round(size - 2 * third))
        ctx.fillRect(Math.round(spot.x - size / 2 + third), Math.round(spot.y - size / 2), Math.round(size - 2 * third), size)
        ctx.fillRect(Math.round(spot.x - size / 2 + 1), Math.round(spot.y - size / 2 + 1), size - 2, size - 2)
    }

    // Something in the sky is { tell: "body", "star" or "constellation", what }.
    function nameOf(thing) { return thing.tell === "body" ? bodyName(thing.what.body) : thing.tell === "star" ? thing.what[1] : thing.tell === "shower" ? glossary.entry(thing.what.key).name : thing.what.name }
    function stands(thing, ms) {
        if (thing.tell === "body") return Sky.where(thing.what.body, ms, seer)
        if (thing.tell === "shower") return Sky.apparent(Sky.pointer(ms, seer)(thing.what.place[0], thing.what.place[1]))
        const i = thing.what[0] * 4, at = thing.tell === "star" ? [Data.STARS[i], Data.STARS[i + 1]] : thing.what.at
        return Sky.apparent(Sky.pointer(ms, seer)(at[0], at[1]))
    }
    function risesAt(thing) { return Sky.rises(shown, ms => stands(thing, ms).up) }
    // By name, in this language or English: those that begin with it, then any.
    function find(text) {
        const word = text.trim().toLowerCase()
        if (!word) return null
        const all = ["Moon", "Sun"].concat(Sky.PLANETS).map(b => ({ tell: "body", what: { body: b }, names: [bodyName(b), b] }))
            .concat(Data.NAMED.map(s => ({ tell: "star", what: s, names: [s[1]] })), Data.CONSTELLATIONS.map(c => ({ tell: "constellation", what: c, names: [c.name, c.en] })))
        const fits = test => all.find(one => one.names.some(n => test(n.toLowerCase())))
        const found = fits(n => n === word) || fits(n => n.startsWith(word)) || fits(n => n.includes(word))
        return found ? { tell: found.tell, what: found.what } : null
    }
    function above(up) { return qsTr("%1° up").arg(Math.round(up).toLocaleString(Qt.locale(), "f", 0)) }

    Component.onCompleted: Qt.callLater(start)
    onSeerChanged: Qt.callLater(start)

    component Text_: Label {
        Layout.fillWidth: true
        horizontalAlignment: Text.AlignLeft
        wrapMode: Text.Wrap
    }

    ColumnLayout {
        visible: !root.placed
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.margins: 28
        spacing: 16
        Title { Layout.fillWidth: true; text: qsTr("Night sky") }
        Text_ { text: qsTr("Pick a town to see the stars and planets above it.") }
        PixelButton { text: qsTr("Pick a town"); onClicked: win.go("weather") }
    }

    RowLayout {
        visible: root.placed
        anchors.fill: parent
        anchors.margins: root.immersive ? 0 : 28
        spacing: 28

        ColumnLayout {
            Layout.fillWidth: root.dome && (root.wide || root.immersive)
            Layout.minimumWidth: 0
            Layout.preferredWidth: root.dome ? root.width * 0.64 : Math.min(root.width * 0.56, root.height - 220)
            Layout.fillHeight: true
            spacing: 12

            RowLayout {
                visible: !root.immersive
                Layout.fillWidth: true
                spacing: 12
                Choice {
                    objectName: "skyView"
                    options: [{ value: true, label: qsTr("Dome") }, { value: false, label: qsTr("Circle") }]
                    value: root.dome
                    onChosen: value => look.skyDome = value
                }
                PixelField {
                    id: finder
                    objectName: "finder"
                    visible: root.dome
                    Layout.fillWidth: true
                    Layout.minimumWidth: 60
                    placeholderText: missed ? qsTr("Nothing by that name") : qsTr("Find a star or planet")
                    property bool missed: false
                    onTextEdited: missed = false
                    onAccepted: {
                        const found = root.find(text)
                        missed = !found && text.trim() !== ""
                        text = ""
                        if (!found) return
                        dome.aim(found)
                        focus = false
                    }
                    Keys.onEscapePressed: { text = ""; missed = false; focus = false }
                }
                PixelButton { objectName: "immerse"; visible: root.dome; flat: true; text: qsTr("Immerse"); onClicked: root.immerse() }
                PixelButton {
                    objectName: "wide"
                    visible: root.dome
                    flat: true
                    text: root.wide ? qsTr("Show details") : qsTr("Hide details")
                    onClicked: root.wide = !root.wide
                }
            }
            SkyDome {
                id: dome
                objectName: "skyDome"
                visible: root.dome
                sky: root
                Layout.fillWidth: true
                Layout.fillHeight: true
            }

            Item {
                id: chart
                objectName: "sky"
                visible: !root.dome
                Layout.fillWidth: true
                Layout.preferredHeight: width
                readonly property real middle: width / 2
                readonly property real rim: middle - 22

                // Looking up, east is on the left when south is at the bottom.
                function at(p) {
                    const r = (90 - p.up) / 90 * rim, a = (p.way - root.facing) * Math.PI / 180
                    return Qt.point(middle + Math.sin(a) * r, middle + Math.cos(a) * r)
                }

                Canvas {
                    id: canvas
                    objectName: "chartOfSky"
                    anchors.fill: parent
                    readonly property var ready: visible && win.foreground && [root.shown, root.facing, root.names, root.seer, chart.width, win.font.family]
                    // What was drawn where, for the mouse: { x, y, reach, tell }.
                    property var spots: []
                    onReadyChanged: if (ready) requestPaint()
                    onPaint: {
                        const ctx = getContext("2d"), found = []
                        ctx.reset()
                        if (!root.seer || !root.shown) return
                        const c = chart.middle, turn = Sky.turner(root.shown, root.seer), light = root.light
                        ctx.fillStyle = root.air
                        ctx.beginPath()
                        ctx.arc(c, c, chart.rim, 0, Math.PI * 2)
                        ctx.fill()
                        ctx.save()
                        ctx.clip()
                        ctx.lineWidth = 1
                        // Where the brightest stars' own names go, for the others to keep clear of.
                        const taken = light < 0.8 ? Data.NAMED.filter(s => Data.STARS[s[0] * 4 + 2] < 1.3).map(s => turn(Data.STARS[s[0] * 4], Data.STARS[s[0] * 4 + 1])).filter(p => p.up > 0).map(p => chart.at(p)) : []
                        for (const one of Data.CONSTELLATIONS) {
                            ctx.strokeStyle = "rgba(130,165,215,0.42)"
                            let sum = [0, 0, 0]
                            for (const line of one.lines) {
                                let last = null
                                for (let i = 0; i < line.length; i += 2) {
                                    const p = turn(line[i], line[i + 1]), spot = p.up > -12 ? chart.at(p) : null
                                    if (spot && last) {
                                        ctx.beginPath()
                                        ctx.moveTo(last.x, last.y)
                                        ctx.lineTo(spot.x, spot.y)
                                        ctx.stroke()
                                    }
                                    if (spot && p.up > 0) sum = [sum[0] + spot.x, sum[1] + spot.y, sum[2] + 1]
                                    last = spot
                                }
                            }
                            // Named once a good part of it is up.
                            if (sum[2] < 2 || turn(one.at[0], one.at[1]).up < 6) continue
                            const x = sum[0] / sum[2], y = sum[1] / sum[2]
                            found.push({ x: x, y: y, reach: 26, tell: "constellation", what: one })
                            if (root.names && one.rank < (chart.rim < 210 ? 2 : 3)) {
                                ctx.fillStyle = "rgba(150,180,225,0.75)"
                                ctx.font = "11px '" + win.font.family + "'"
                                ctx.textAlign = "center"
                                const near = taken.find(t => Math.abs(t.y - 4 - y) < 13 && x + 55 > t.x && x - 55 < t.x + 75)
                                ctx.fillText(one.name, x, near ? near.y + 14 : y)
                            }
                        }
                        for (let i = 0; i < Data.STARS.length; i += 4) {
                            const magnitude = Data.STARS[i + 2]
                            // The faint ones go first as the sky brightens.
                            if (magnitude > 5 - 6 * light) break
                            const p = turn(Data.STARS[i], Data.STARS[i + 1])
                            if (p.up < 0) continue
                            const spot = chart.at(p), size = root.starSize(magnitude)
                            ctx.fillStyle = root.starTint(Data.STARS[i + 3])
                            ctx.globalAlpha = magnitude < 3 ? 1 : 0.75
                            ctx.fillRect(Math.round(spot.x - size / 2), Math.round(spot.y - size / 2), size, size)
                        }
                        ctx.globalAlpha = 1
                        for (const star of Data.NAMED) {
                            const i = star[0] * 4, p = turn(Data.STARS[i], Data.STARS[i + 1])
                            if (p.up < 0) continue
                            const spot = chart.at(p)
                            found.push({ x: spot.x, y: spot.y, reach: 9, tell: "star", what: star, up: p.up, way: p.way })
                            if (root.names && Data.STARS[i + 2] < 1.3 && light < 0.8) {
                                ctx.fillStyle = "rgba(240,240,250,0.8)"
                                ctx.font = "11px '" + win.font.family + "'"
                                ctx.textAlign = "left"
                                ctx.fillText(star[1], spot.x + 6, spot.y - 4)
                            }
                        }
                        for (const body of root.bodies.slice().reverse()) {
                            if (body.up < 0) continue
                            const spot = chart.at(body), size = body.body === "Sun" || body.body === "Moon" ? 14 : 7
                            root.pixelDisk(ctx, spot, size, root.colors[body.body])
                            found.push({ x: spot.x, y: spot.y, reach: 14, tell: "body", what: body })
                            ctx.font = "12px '" + win.font.family + "'"
                            ctx.textAlign = "left"
                            ctx.fillText(root.bodyName(body.body), spot.x + size / 2 + 4, spot.y + 4)
                        }
                        ctx.restore()
                        ctx.strokeStyle = Qt.alpha(theme.foreground, 0.35)
                        ctx.beginPath()
                        ctx.arc(c, c, chart.rim, 0, Math.PI * 2)
                        ctx.stroke()
                        spots = found
                    }
                }
                Repeater {
                    model: 8
                    Label {
                        required property int index
                        readonly property real turn_: (index * 45 - root.facing) * Math.PI / 180
                        x: chart.middle + Math.sin(turn_) * (chart.rim + 11) - width / 2
                        y: chart.middle + Math.cos(turn_) * (chart.rim + 11) - height / 2
                        text: root.letters[index]
                        font.pixelSize: index % 2 ? 10 : 13
                        color: index % 2 ? theme.foreground : theme.accent
                    }
                }
                MouseArea {
                    id: hand
                    anchors.fill: parent
                    preventStealing: true
                    property real grabbed: 0
                    property real before: 0
                    property bool moved: false
                    cursorShape: pressed && moved ? Qt.ClosedHandCursor : Qt.OpenHandCursor
                    function angle(mouse) { return Math.atan2(mouse.x - chart.middle, mouse.y - chart.middle) * 180 / Math.PI }
                    onPressed: mouse => { grabbed = angle(mouse); before = root.facing; moved = false }
                    onPositionChanged: mouse => {
                        const by = angle(mouse) - grabbed
                        if (Math.abs(((by + 540) % 360) - 180) > 2) moved = true
                        if (moved) root.facing = (before - by + 720) % 360
                    }
                    onClicked: mouse => { if (!moved) root.tell(mouse.x, mouse.y) }
                }
            }
            PixelSlider {
                visible: !root.immersive
                objectName: "hour"
                Layout.fillWidth: true
                from: root.noon
                to: root.noon + Sky.DAY
                stepSize: 5 * Sky.MINUTE
                value: root.shown
                onMoved: root.shown = value
                Accessible.name: qsTr("Time")
            }
            Flow {
                visible: !root.immersive
                Layout.fillWidth: true
                spacing: 6
                PixelButton { objectName: "nightBefore"; flat: true; text: qsTr("Night before"); onClicked: root.another(-1) }
                PixelButton { objectName: "nightAfter"; flat: true; text: qsTr("Night after"); onClicked: root.another(1) }
                PixelButton { objectName: "skyNow"; flat: true; text: qsTr("Now"); onClicked: { root.now = Date.now(); root.night = 0; root.shown = root.now } }
                PixelButton { flat: true; text: root.names ? qsTr("Hide names") : qsTr("Show names"); onClicked: root.names = !root.names }
            }
            Item { visible: !root.dome; Layout.fillHeight: true }
        }

        Flickable {
            visible: !(root.dome && (root.wide || root.immersive))
            Layout.fillWidth: true
            Layout.fillHeight: true
            contentHeight: side.implicitHeight
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.vertical: ScrollBar {}
            ColumnLayout {
                id: side
                width: parent.width - 14
                spacing: 16
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 6
                    Title { Layout.fillWidth: true; fontSizeMode: Text.HorizontalFit; minimumPixelSize: 15; wrapMode: Text.NoWrap; text: qsTr("Night sky") }
                    Text_ { objectName: "skyTime"; color: theme.accent; text: root.shown ? root.day(root.shown, "ddd d MMMM") + ", " + root.clock(root.shown) : "" }
                    Text_ { textFormat: Text.PlainText; opacity: 0.75; text: !root.placed ? "" : root.dome ? qsTr("Over %1. Drag to look around and scroll to zoom. Directions are from true north, which can be some degrees off a magnetic compass.").arg(root.place.name) : qsTr("Over %1. Hold it above your head, and drag it round to face another way.").arg(root.place.name) }
                    Text_ { visible: root.sunUp > -6; opacity: 0.75; text: root.sunUp > 0 ? qsTr("The Sun is up now, so the stars are hidden.") : qsTr("It isn't dark yet; only the brightest show.") }
                }
                Text_ {
                    visible: !!root.times
                    lineHeight: 1.3
                    text: !root.times ? "" : [
                        root.times.set ? qsTr("Sunset %1").arg(root.clock(root.times.set)) : "", root.times.dark ? qsTr("Fully dark from %1 to %2").arg(root.clock(root.times.dark)).arg(root.clock(root.times.light || root.times.dawn)) : qsTr("It doesn't get fully dark"),
                        root.times.rise ? qsTr("Sunrise %1").arg(root.clock(root.times.rise)) : "", qsTr("Moon %1% lit").arg(Math.round(Sky.moonLit(root.shown || root.now) * 100).toLocaleString(Qt.locale(), "f", 0))
                    ].filter(s => s !== "").join("\n")
                }
                Title { Layout.fillWidth: true; text: qsTr("Planets this night"); small: true }
                Repeater {
                    model: root.planets
                    ColumnLayout {
                        id: planet
                        required property var modelData
                        objectName: "planet." + modelData.body
                        Layout.fillWidth: true
                        spacing: 2
                        opacity: modelData.from ? 1 : 0.55
                        HoverHandler { id: over; cursorShape: Qt.PointingHandCursor; enabled: planet.modelData.from > 0 }
                        // Goes to when it stands highest.
                        TapHandler { enabled: planet.modelData.from > 0; onTapped: { root.shown = planet.modelData.best; if (root.dome) dome.aim({ tell: "body", what: { body: planet.modelData.body } }) } }
                        RowLayout {
                            spacing: 8
                            Rectangle { Layout.preferredWidth: 10; Layout.preferredHeight: 10; color: root.colors[planet.modelData.body]; border.color: Qt.alpha(theme.foreground, 0.3) }
                            Label { text: root.bodyName(planet.modelData.body); font.underline: over.hovered }
                        }
                        Text_ {
                            opacity: 0.75
                            font.pixelSize: 12
                            text: planet.modelData.from ? qsTr("%1 to %2, highest in the %3").arg(root.clock(planet.modelData.from)).arg(root.clock(planet.modelData.to)).arg(root.way(planet.modelData.way)) : qsTr("Too near the Sun to see")
                        }
                    }
                }
                Title { Layout.fillWidth: true; text: qsTr("Coming up"); small: true }
                Repeater {
                    model: root.coming
                    ColumnLayout {
                        id: event
                        required property var modelData
                        objectName: "event." + modelData.key
                        Layout.fillWidth: true
                        spacing: 2
                        HoverHandler { id: eventOver; cursorShape: Qt.PointingHandCursor }
                        TapHandler { onTapped: info.show(event.modelData.key) }
                        Text_ {
                            font.underline: eventOver.hovered
                            text: event.modelData.kind === "shower" ? glossary.entry(event.modelData.key).name
                                : event.modelData.kind === "lunar" ? (event.modelData.total ? qsTr("Total eclipse of the Moon") : qsTr("Partial eclipse of the Moon"))
                                : event.modelData.total ? qsTr("Total eclipse of the Sun") : qsTr("Partial eclipse of the Sun, %1% covered").arg(Math.round(event.modelData.covered * 100).toLocaleString(Qt.locale(), "f", 0))
                        }
                        Text_ {
                            opacity: 0.75
                            font.pixelSize: 12
                            text: event.modelData.kind === "shower" ? root.day(event.modelData.ms, "d MMMM yyyy") + "  ·  " + (event.modelData.moon < 0.4 ? qsTr("dark sky, good year") : qsTr("bright Moon"))
                                : root.day(event.modelData.ms, "d MMMM yyyy") + ", " + root.clock(event.modelData.ms)
                        }
                        PixelButton { objectName: "show." + event.modelData.key; visible: root.dome && event.modelData.kind === "shower"; flat: true; text: qsTr("Show where"); font.pixelSize: 12; onClicked: root.showShower(event.modelData.key, event.modelData.ms) }
                    }
                }
            }
        }
    }

    // The keyboard's way round the dome.
    function turn(across, up) { if (root.dome) dome.nudge(across, up) }
    function face(direction) { if (root.dome) dome.face(direction); else facing = direction }
    function zoom(by) { if (root.dome) dome.zoom(by) }

    // What is nearest the pointer, planets before stars before constellations.
    function nearest(spots, x, y) {
        for (const kind of ["body", "star", "shower", "constellation"]) {
            const near = spots.filter(s => s.tell === kind && Math.hypot(s.x - x, s.y - y) < s.reach).sort((a, b) => Math.hypot(a.x - x, a.y - y) - Math.hypot(b.x - x, b.y - y))[0]
            if (near) return near
        }
        return null
    }
    function tell(x, y) {
        const near = nearest(canvas.spots, x, y)
        if (near) explain(near.tell === "body" ? Object.assign({}, near, { up: near.what.up, way: near.what.way }) : near)
    }
    function explain(thing) {
        if (thing.tell === "shower") return info.show(thing.what.key)
        const what = thing.what, stands = thing.tell === "constellation" ? "" : thing.up < 0 ? qsTr("Below the horizon") : qsTr("In the %1, %2").arg(way(thing.way)).arg(above(thing.up))
        if (thing.tell === "body") info.tell(Object.assign({ group: "sky", key: "", icon: what.body === "Sun" ? "almanac" : what.body === "Moon" ? "moon" : "sky", name: bodyName(what.body) }, about[what.body]), stands)
        else if (thing.tell === "star") {
            const home = Data.CONSTELLATIONS.find(c => c.id === what[2])
            info.tell({ group: "sky", key: "", icon: "sky", name: what[1], wiki: what[3], text: qsTr("A star in the constellation %1. Its magnitude is %2; the lower the number, the brighter it is, and the faintest you can see is about 6.").arg(home ? home.name : what[2]).arg(Data.STARS[what[0] * 4 + 2].toLocaleString(Qt.locale(), "f", 1)) }, stands)
        } else info.tell({ group: "sky", key: "", icon: "sky", name: what.name, wiki: what.wiki, text: qsTr("A constellation, one of the 88 the whole sky is divided into.") }, what.en !== what.name ? what.en : "")
    }
}
