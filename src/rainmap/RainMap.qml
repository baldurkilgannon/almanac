import QtQuick
import Pixel 1.0

// The world map with the rain over it. Whoever is in view tells the radar where to look.
Item {
    id: root

    property real latitude: placed ? weather.place.latitude : 25
    property real longitude: placed ? weather.place.longitude : 0
    property real zoom: 7
    // One that can't be moved.
    property bool still: false
    // Which of radar.frames is shown.
    property int index: weather.radar.frames.length - 1
    readonly property var frame: weather.radar.enabled ? weather.radar.frames[index] : undefined
    readonly property bool placed: weather.place.latitude !== undefined
    readonly property real all: 256 * Math.pow(2, zoom)
    readonly property real least: Math.max(2, Math.log2(Math.max(1, height) / 256), Math.log2(Math.max(1, width) / 512))
    // Closer than this the rain, the finest there is, is only big squares.
    readonly property real most: 11
    readonly property bool viewing: visible && win.foreground
    // Kilometres in a pixel, in the middle of the map.
    readonly property real km: 40075.017 * Math.cos(latitude * Math.PI / 180) / all

    function ask() { if (viewing) weather.radar.look(latitude, longitude, zoom, width, height) }
    onViewingChanged: viewing ? ask() : weather.radar.leave()
    Component.onCompleted: ask()
    onLatitudeChanged: ask()
    onLongitudeChanged: ask()
    onZoomChanged: ask()
    onWidthChanged: ask()
    onHeightChanged: ask()
    onLeastChanged: if (!still && zoom < least) zoom = least
    // Picking a town, even the same one, clears the radar.
    Connections {
        target: weather
        function onPlaceChanged() { root.ask() }
    }

    function centre(x, y) {
        const half = Math.min(0.5, height / 2 / all), spot = map.place(x, Math.max(half, Math.min(1 - half, y)))
        longitude = spot.x
        latitude = spot.y
    }
    function pan(dx, dy) {
        const middle = map.spot(latitude, longitude)
        centre(middle.x - dx / all, middle.y - dy / all)
    }
    // Closer by so much, with the land under x, y staying where it is.
    function closer(by, x, y) {
        const to = Math.max(least, Math.min(most, zoom + by))
        const middle = map.spot(latitude, longitude), dx = (x === undefined ? 0 : x - width / 2) / all, dy = (y === undefined ? 0 : y - height / 2) / all
        const shrink = 1 - Math.pow(2, zoom - to)
        zoom = to
        centre(middle.x + dx * shrink, middle.y + dy * shrink)
    }

    clip: true

    WorldMap {
        id: map
        anchors.fill: parent
        kind: look.mapKind
        latitude: root.latitude
        longitude: root.longitude
        zoom: root.zoom
        block: look.style === "pixel" ? 2 : 1
        light: theme.light
        background: theme.background
        foreground: theme.foreground
        fontFamily: look.textFont
        town: root.placed ? weather.place : ({})
        rain: root.frame ? root.frame.tiles : []
        beyond: weather.radar.enabled ? weather.radar.beyond : []
    }

    DragHandler {
        enabled: !root.still
        target: null
        cursorShape: active ? Qt.ClosedHandCursor : Qt.ArrowCursor
        property point last
        onActiveChanged: last = Qt.point(0, 0)
        onTranslationChanged: {
            root.pan(translation.x - last.x, translation.y - last.y)
            last = Qt.point(translation.x, translation.y)
        }
    }
    WheelHandler {
        enabled: !root.still
        acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
        onWheel: event => root.closer(event.angleDelta.y / 240, event.x, event.y)
    }
    PinchHandler {
        enabled: !root.still
        target: null
        property real last: 1
        onActiveChanged: last = 1
        onActiveScaleChanged: {
            root.closer(Math.log2(activeScale / last), centroid.position.x, centroid.position.y)
            last = activeScale
        }
    }
    TapHandler {
        enabled: !root.still
        onDoubleTapped: point => root.closer(1, point.position.x, point.position.y)
    }
}
