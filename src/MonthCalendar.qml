import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "Year.js" as Year

// A month as on a wall calendar: holidays marked, with the new and full moons.
ColumnLayout {
    id: root

    required property real now
    required property bool south
    required property string show
    required property string country
    // The event picked: { kind, key, ms }.
    property var chosen: null
    signal picked(var event)

    // The month on view, counted from year 0, so that stepping is adding.
    property int month: monthOf(now)
    function monthOf(ms) { const d = new Date(ms); return d.getFullYear() * 12 + d.getMonth() }
    function turnTo(ms) { month = monthOf(ms) }
    onNowChanged: if (!chosen) turnTo(now)

    readonly property date first: new Date(Math.floor(month / 12), month % 12, 1)
    readonly property int startsOn: translator.language ? Qt.locale().firstDayOfWeek % 7 : 0
    readonly property int before: (first.getDay() - startsOn + 7) % 7
    readonly property int length: new Date(first.getFullYear(), first.getMonth() + 1, 0).getDate()
    readonly property var events: Year.byDay(first.getTime(), new Date(first.getFullYear(), first.getMonth() + 1, 1).getTime(), south, show, country)

    spacing: 6

    RowLayout {
        Layout.fillWidth: true
        spacing: 6
        Title {
            objectName: "month"
            Layout.fillWidth: true
            small: true
            text: translator.language ? root.first.toLocaleString(Qt.locale(), "MMMM yyyy") : ""
        }
        PixelButton { objectName: "monthNow"; visible: root.month !== root.monthOf(root.now); flat: true; text: qsTr("Today"); onClicked: root.turnTo(root.now) }
        PixelButton { objectName: "monthBefore"; implicitWidth: 40; flat: true; text: "‹"; Accessible.name: qsTr("Month before"); onClicked: --root.month }
        PixelButton { objectName: "monthAfter"; implicitWidth: 40; flat: true; text: "›"; Accessible.name: qsTr("Month after"); onClicked: ++root.month }
    }
    Grid {
        id: grid
        Layout.fillWidth: true
        columns: 7
        readonly property real cell: Math.floor(width / 7)
        Repeater {
            model: 7
            Label {
                required property int index
                width: grid.cell
                height: 24
                horizontalAlignment: Text.AlignHCenter
                font.pixelSize: 12
                opacity: 0.65
                text: translator.language ? Qt.locale().dayName((root.startsOn + index) % 7, Locale.ShortFormat) : ""
            }
        }
        Repeater {
            // Always six weeks, so that nothing below moves from month to month.
            model: 42
            Item {
                id: cell
                required property int index
                readonly property int day: index - root.before + 1
                readonly property bool real_: day >= 1 && day <= root.length
                readonly property var events: real_ && root.events[day] || []
                readonly property var main: events.filter(Year.isMain)
                readonly property var moon: events.find(e => e.kind === "full" || e.kind === "new")
                readonly property bool today: real_ && new Date(root.first.getFullYear(), root.first.getMonth(), day).getTime() === Year.startOfDay(root.now)
                readonly property int at: root.chosen ? events.findIndex(e => e.key === root.chosen.key && Year.startOfDay(e.ms) === Year.startOfDay(root.chosen.ms)) : -1
                objectName: "date." + day
                width: grid.cell
                height: 40
                Panel {
                    anchors.fill: parent
                    anchors.margins: 1
                    visible: cell.today || cell.at >= 0 || cell.events.length > 0 && over.hovered
                    color: cell.at >= 0 ? theme.colors.selection : "transparent"
                    edge: cell.today || over.hovered && cell.events.length ? theme.accent : Qt.alpha(theme.foreground, 0.25)
                }
                Label {
                    anchors.horizontalCenter: parent.horizontalCenter
                    y: 6
                    text: cell.real_ ? cell.day : ""
                    color: cell.main.length ? theme.accent : theme.foreground
                    opacity: cell.events.length || cell.today ? 1 : 0.8
                }
                Row {
                    anchors.horizontalCenter: parent.horizontalCenter
                    y: 28
                    spacing: 3
                    Repeater {
                        model: Math.min(3, cell.events.length - (cell.moon ? 1 : 0))
                        Rectangle {
                            required property int index
                            width: 5
                            height: 5
                            radius: look.style === "soft" ? 2.5 : 0
                            color: index < cell.main.length ? theme.accent : Qt.alpha(theme.foreground, 0.55)
                        }
                    }
                    // Round: the Moon, bright when full.
                    Rectangle {
                        visible: !!cell.moon
                        width: 6
                        height: 6
                        radius: 3
                        color: cell.moon && cell.moon.kind === "full" ? theme.foreground : "transparent"
                        border.color: theme.foreground
                        border.width: 1
                    }
                }
                HoverHandler { id: over; cursorShape: cell.events.length ? Qt.PointingHandCursor : Qt.ArrowCursor }
                // Again for the next one of the same day.
                TapHandler { onTapped: if (cell.events.length) root.picked(cell.events[(cell.at + 1) % cell.events.length]) }
            }
        }
    }
}
