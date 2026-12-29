import QtQml
import "Day.mjs" as Day
import "Moon.js" as Moon

// The town's day: when the sun and moon come and go, by its own clock.
QtObject {
    id: root

    property real now: 0
    property int ahead: 0
    readonly property bool placed: !!weather.place.name && weather.zoned
    readonly property real wall: weather.days, placed ? weather.wall(now) : 0
    readonly property real midnight: Math.floor(wall / 86400000) * 86400000 + ahead * 86400000
    readonly property var sun: weather.days, placed && now > 0 ? at(midnight) : ({ start: 0, rise: 0, set: 0, feeding: [], rating: 1 })
    // Far north a day can lack a sunrise or a sunset.
    readonly property bool usual: sun.rise > 0 && sun.set > sun.rise

    function at(midnight) {
        const day = Day.day(weather.real(midnight), weather.place, weather.real(midnight + 86400000)), local = { start: midnight }
        for (const key of Object.keys(day)) if (key !== "start") local[key] = day[key] > 0 ? weather.wall(day[key]) : 0
        local.feeding = Day.feeding(day).map(f => Object.assign({}, f, { at: weather.wall(f.at), from: weather.wall(f.from), to: weather.wall(f.to) }))
        local.phase = Moon.phase(day.start + 43200000)
        local.rating = Day.rating(day, local.phase)
        return local
    }
    function clock(ms) { return translator.language && ms > 0 ? weather.clock(ms) : "–" }
    function span(from, to) { return qsTr("%1 – %2").arg(clock(from)).arg(clock(to)) }
}
