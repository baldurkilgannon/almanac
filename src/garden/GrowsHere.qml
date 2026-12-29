import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "Biome.js" as Biome
import "Grows.js" as Grows

// What does well in the town's climate, to look up or to add to one's own plants.
ColumnLayout {
    id: root

    readonly property var found: Grows.here(weather.climate, weather.place)
    readonly property var reasons: ({
        summer: qsTr("The summer is warm and long enough for it."),
        headStart: qsTr("The summer is just long enough: start it indoors, or buy young plants."),
        allSummer: qsTr("The summer stays cool enough for it all season."),
        springAutumn: qsTr("It likes cool weather: grow it in spring and autumn, not in the summer heat."),
        coolMonths: qsTr("It likes cool weather: grow it in the cooler months."),
        zone: qsTr("It comes back every year, and gets through a winter like the ones here (zone %1).").arg(weather.climate.zone || ""),
        native: qsTr("It grows wild in this part of the world, so it suits the weather, and the insects and birds here know it.")
    })
    // Not `visible`: that is false while the page is hidden, and would keep it so.
    readonly property bool known: found.vegetables.length > 0 || found.natives.length > 0
    spacing: 10

    component Kind: ColumnLayout {
        id: kind
        property string title
        property var list: []
        visible: list.length > 0
        Layout.fillWidth: true
        spacing: 6
        Label { text: kind.title; color: theme.accent }
        Flow {
            Layout.fillWidth: true
            spacing: 6
            Repeater {
                model: kind.list
                PixelButton {
                    required property var modelData
                    objectName: "grows." + modelData.key
                    text: greenery.name(modelData.key)
                    onClicked: {
                        const known = glossary.entries.find(e => e.key === "plant." + modelData.key)
                        const why = root.reasons[modelData.why]
                        info.tell(known ? Object.assign({}, known, { text: why + "\n\n" + known.text, grow: modelData.key })
                            : { group: "garden", key: "", icon: "garden", name: greenery.name(modelData.key), wiki: greenery.articles[modelData.key] || greenery.name(modelData.key), text: why, grow: modelData.key }, "")
                    }
                }
            }
        }
    }

    Title { text: qsTr("Grows well here"); small: true }
    Kind { title: qsTr("Vegetables and herbs"); list: root.found.vegetables }
    Kind { title: qsTr("Fruit and other plants that stay"); list: root.found.lasting }
    Kind { title: qsTr("Native to the region"); list: root.found.natives }
    Label {
        Layout.fillWidth: true
        horizontalAlignment: Text.AlignLeft
        wrapMode: Text.Wrap
        opacity: 0.6
        font.pixelSize: 12
        text: qsTr("Worked out from the town's frosts, warmth and rain. Soil, shade and your own corner matter as much; a local nursery knows the varieties.")
    }
}
