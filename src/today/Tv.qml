import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts
import "Year.js" as Year

// The day on one screen, for a television: see tv.h. It is 960 by 540 and drawn twice
// as large on a full HD one, so the smallest text, 14, can be read across a room.
ApplicationWindow {
    id: win

    // What the parts ask of the window they are in.
    property real minute: Date.now()
    readonly property bool foreground: true
    readonly property bool rightToLeft: Qt.application.layoutDirection === Qt.RightToLeft

    // Some televisions cut off the edges.
    readonly property real side: width * 0.05
    readonly property real edge: height * 0.05
    readonly property bool south: String(backend.plugins.moon.settings.hemisphere).toLowerCase() === "south"
    readonly property var points: Year.wheel(minute, south)
    readonly property var coming: points.reduce((a, b) => b.ms < a.ms ? b : a)
    readonly property int age: Math.floor((minute - weather.updated) / 3600000)

    function wait(ms) {
        const days = Year.daysUntil(minute, ms)
        return days === 0 ? qsTr("today") : days === 1 ? qsTr("tomorrow") : qsTr("in %Ln days", "", days)
    }

    width: 960
    height: 540
    color: theme.background
    font.family: look.textFont
    font.pixelSize: 15
    font.features: ({ "tnum": 1 })

    Material.theme: theme.light ? Material.Light : Material.Dark
    Material.accent: theme.accent
    Material.background: theme.background
    Material.foreground: theme.foreground

    Glossary { id: glossary }
    DayWeather { id: dayWeather }

    Item {
        anchors.fill: parent
        LayoutMirroring.enabled: win.rightToLeft
        LayoutMirroring.childrenInherit: true

        Tree {
            objectName: "tree"
            tv: true
            inset: win.side
            anchors { left: today.right; right: parent.right; top: parent.top; bottom: year.top; bottomMargin: 10 }
            now: win.minute
            south: win.south
        }

        ColumnLayout {
            id: today
            objectName: "weatherSide"
            anchors { left: parent.left; top: parent.top; bottom: parent.bottom; leftMargin: win.side; topMargin: win.edge; bottomMargin: win.edge }
            width: Math.round((win.width - 2 * win.side) * 0.655)
            spacing: 2

            RowLayout {
                Layout.fillWidth: true
                spacing: 12
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 2
                    Title {
                        objectName: "today"
                        Layout.fillWidth: true
                        text: translator.language ? new Date(win.minute).toLocaleString(Qt.locale(), "dddd d MMMM") : ""
                    }
                    Label {
                        objectName: "age"
                        visible: win.age >= 1
                        color: theme.accent
                        text: win.age < 48 ? qsTr("This forecast is %Ln hours old", "", win.age) : qsTr("This forecast is %Ln days old", "", Math.floor(win.age / 24))
                    }
                }
                MoonDisc { objectName: "moon"; Layout.preferredWidth: 46; Layout.preferredHeight: 46; now: win.minute; south: win.south }
                ColumnLayout {
                    spacing: 2
                    Label { objectName: "phase"; text: glossary.entry(Year.phaseKey(win.minute)).name }
                    Label { font.pixelSize: 14; opacity: 0.65; text: qsTr("%1% lit").arg(Year.litPercent(win.minute).toLocaleString(Qt.locale(), 'f', 0)) }
                }
            }
            Item { Layout.fillHeight: true }
            NextHours { tv: true; Layout.fillWidth: true }
            Item { Layout.fillHeight: true }
            Title { text: qsTr("The week"); small: true }
            DayStrip { objectName: "week"; tv: true; Layout.fillWidth: true; days: weather.days.slice(0, 7) }
        }

        ColumnLayout {
            id: year
            objectName: "yearSide"
            anchors { left: today.right; right: parent.right; bottom: parent.bottom; leftMargin: 28; rightMargin: win.side; bottomMargin: win.edge }
            spacing: 8
            DayCard { id: card; visible: look.tarot && !!deck; tv: true; brief: true; Layout.fillWidth: true; now: win.minute }
            Item {
                Layout.fillWidth: true
                Layout.leftMargin: -14
                Layout.preferredHeight: 2 * wheel.rim + 54
                YearWheel {
                    id: wheel
                    objectName: "yearWheel"
                    tv: true
                    anchors.centerIn: parent
                    width: parent.width
                    height: width
                    now: win.minute
                    points: win.points
                    names: glossary.byKey
                    chosen: win.coming.key
                }
            }
            Label {
                objectName: "coming"
                Layout.fillWidth: true
                Layout.leftMargin: -14
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.Wrap
                color: theme.accent
                text: qsTr("%1, %2").arg(glossary.entry(win.coming.key).name).arg(win.wait(win.coming.ms))
            }
        }
    }
}
