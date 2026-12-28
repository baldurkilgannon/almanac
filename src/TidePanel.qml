import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "Outdoors.js" as Outdoors

// High and low water, with the sea's level from a little before now to tomorrow.
ColumnLayout {
    id: root

    readonly property bool typing: field.activeFocus
    property bool changing: false
    readonly property real now: win.minute
    readonly property var coming: tides.tides.filter(t => t.time > now)
    readonly property bool shown: tides.on && coming.length > 0
    readonly property bool viewed: visible && win.foreground
    onViewedChanged: tides.view(viewed)
    Component.onDestruction: if (viewed) tides.view(false)
    // Kept fresh while looked at.
    onNowChanged: if (viewed) tides.refresh()

    function clock(ms) { return translator.language ? weather.clock(weather.wall(ms)) : "" }
    function tall(metres) { return weather.imperial ? qsTr("%1 ft").arg((metres * 3.28084).toLocaleString(Qt.locale(), "f", 1)) : qsTr("%1 m").arg(metres.toLocaleString(Qt.locale(), "f", 1)) }
    function far(km) { return weather.imperial ? qsTr("%1 mi").arg(Math.round(km / 1.609344).toLocaleString(Qt.locale(), "f", 0)) : qsTr("%1 km").arg(Math.round(km).toLocaleString(Qt.locale(), "f", 0)) }
    spacing: 12

    component Text_: Label {
        Layout.fillWidth: true
        horizontalAlignment: Text.AlignLeft
        wrapMode: Text.Wrap
    }

    RowLayout {
        Layout.fillWidth: true
        Title { Layout.fillWidth: true; text: qsTr("Tides"); small: true }
        PixelButton { visible: tides.on; flat: true; text: root.changing ? qsTr("Cancel") : qsTr("Another station"); onClicked: root.changing = !root.changing }
        PixelButton { visible: tides.on; flat: true; text: qsTr("Turn off"); onClicked: { root.changing = false; tides.on = false } }
    }
    Text_ {
        visible: !tides.on
        text: qsTr("In the US this asks NOAA for the nearest tide station's times; only the station's number is sent. Elsewhere it sends your town's rounded position to Open-Meteo.")
    }
    PixelButton { objectName: "showTides"; visible: !tides.on; text: qsTr("Show tides"); onClicked: tides.on = true }

    Text_ {
        visible: tides.on && !!tides.station.name
        objectName: "tideStation"
        opacity: 0.75
        text: !tides.station.name ? "" : [tides.station.name, tides.station.state].filter(s => !!s).join(", ")
            + (weather.place.name ? "  ·  " + qsTr("%1 from %2").arg(root.far(tides.station.km)).arg(weather.place.name) : "")
    }
    Text_ {
        objectName: "tideNow"
        visible: root.shown
        text: !root.shown ? "" : (root.coming[0].high ? qsTr("The water is rising. High water at %1, %2.") : qsTr("The water is falling. Low water at %1, %2."))
            .arg(root.clock(root.coming[0].time)).arg(root.tall(root.coming[0].height))
    }
    Item {
        id: graph
        objectName: "tideGraph"
        visible: root.shown
        Layout.fillWidth: true
        Layout.maximumWidth: 980
        implicitHeight: 170
        clip: true
        readonly property real from: root.now - 3 * 3600000
        readonly property real to: from + 36 * 3600000
        readonly property var around: tides.tides.filter(t => t.time > from - 14 * 3600000 && t.time < to + 14 * 3600000)
        readonly property real highest: Math.max(...around.map(t => t.height))
        readonly property real lowest: Math.min(...around.map(t => t.height))
        function x_(ms) { return (ms - from) / (to - from) * width }
        function y_(height) { return 48 + (highest - height) / Math.max(0.05, highest - lowest) * 72 }
        Canvas {
            anchors.fill: parent
            readonly property var ready: visible && win.foreground && [graph.around, graph.from, width, theme.accent, look.style]
            onReadyChanged: if (ready) requestPaint()
            onPaint: {
                const ctx = getContext("2d"), step = look.style === "pixel" ? 3 : 1
                ctx.reset()
                for (let x = 0; x < width; x += step) {
                    const h = Outdoors.height(graph.around, graph.from + x / width * (graph.to - graph.from))
                    if (isNaN(h)) continue
                    const y = Math.round(graph.y_(h) / step) * step
                    ctx.fillStyle = Qt.alpha("#5f9fd0", 0.25)
                    ctx.fillRect(x, y, step, height - y)
                    ctx.fillStyle = "#5f9fd0"
                    ctx.fillRect(x, y, step, Math.max(2, step))
                }
            }
        }
        Repeater {
            model: graph.around.filter(t => t.time > graph.from && t.time < graph.to)
            Label {
                required property var modelData
                x: Math.max(0, Math.min(graph.width - width, graph.x_(modelData.time) - width / 2))
                y: graph.y_(modelData.height) + (modelData.high ? -height - 4 : 6)
                horizontalAlignment: Text.AlignHCenter
                font.pixelSize: 12
                text: root.clock(modelData.time) + "\n" + root.tall(modelData.height)
            }
        }
        Rectangle { x: graph.x_(root.now) - 1; width: 2; height: parent.height; color: theme.foreground; opacity: 0.8 }
        Label { x: graph.x_(root.now) + 6; y: 0; font.pixelSize: 11; text: qsTr("Now") }
    }
    Text_ { visible: tides.on && tides.busy && !root.shown; opacity: 0.75; text: qsTr("Asking for the tides…") }
    Text_ { visible: tides.on && tides.failed; text: qsTr("Couldn't get the tides. Almanac tries again after a while.") }
    Text_ { visible: tides.on && tides.inland && !root.shown; text: qsTr("There is no sea near this town.") }
    Text_ { visible: tides.on && tides.source === ""; text: weather.place.name ? qsTr("No tide station within 80 km (50 miles) of this town. Search for one on a coast you know.") : qsTr("Pick a town, or search for a US tide station.") }

    ColumnLayout {
        visible: tides.on && (root.changing || tides.source === "")
        Layout.fillWidth: true
        RowLayout {
            PixelField {
                id: field
                objectName: "tideSearch"
                Layout.preferredWidth: 300
                maximumLength: 60
                placeholderText: qsTr("US tide station")
                onTextChanged: tides.search(text)
                Keys.onEscapePressed: { focus = false; root.changing = false }
            }
            PixelButton { visible: tides.picked; flat: true; text: qsTr("Use the nearest"); onClicked: { root.changing = false; field.clear(); tides.pick("") } }
        }
        Repeater {
            model: field.text ? tides.found : []
            PixelButton {
                required property var modelData
                required property int index
                objectName: "tideFound." + index
                flat: true
                text: [modelData.name, modelData.state].filter(s => !!s).join(", ")
                onClicked: { root.changing = false; field.focus = false; tides.pick(modelData.id); field.clear() }
            }
        }
    }
    Text_ {
        visible: root.shown
        opacity: 0.6
        font.pixelSize: 12
        textFormat: Text.StyledText
        linkColor: theme.accent
        text: (tides.source === "NOAA" ? qsTr("Predictions by %1.").arg('<a href="https://tidesandcurrents.noaa.gov/">NOAA</a>') + " " + qsTr("Heights are above the average lower low water.")
            : qsTr("Weather data by %1").arg('<a href="https://open-meteo.com/">Open-Meteo.com</a>') + ", CC BY 4.0. " + qsTr("A rough model: near the shore it can be well off."))
            + " " + qsTr("Wind and pressure move the real water. Not for navigation.")
        onLinkActivated: link => Qt.openUrlExternally(link)
    }
}
