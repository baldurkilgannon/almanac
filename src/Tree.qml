import Pixel 1.0
import "Day.mjs" as Day
import "Moon.js" as Moon

// The tree on the Today page, in the season and the light outside the window.
TreeScene {
    property real now: 0
    // Without a town, the middle of the time zone will do.
    property bool south: false
    readonly property var place: weather.place.name ? weather.place : ({ latitude: south ? -35 : 40, longitude: -new Date(now).getTimezoneOffset() / 4 })
    readonly property var heights: now > 0 ? Day.heights(now, place) : ({ sun: 40, moon: -10 })
    readonly property bool southern: place.latitude < 0

    function through(ms) {
        const year = new Date(ms).getFullYear(), start = new Date(year, 0, 1).getTime()
        return ((ms - start) / (new Date(year + 1, 0, 1).getTime() - start) * 12 + (southern ? 6 : 0)) % 12
    }

    // In steps, so it is only drawn again when there is something to see.
    month: Math.round(through(now) * 30) / 30
    sun: Math.round(Math.max(-12, Math.min(14, heights.sun)) * 2) / 2
    moon: Math.round(Math.max(-2, Math.min(20, heights.moon)))
    phase: Math.round(Moon.phase(now) * 60) / 60
    seenFromSouth: southern
}
