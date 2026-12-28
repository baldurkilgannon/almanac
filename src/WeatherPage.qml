import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts
import "Garden.js" as Garden

Flickable {
    id: root

    readonly property bool typing: field.activeFocus || secret.activeFocus || site.activeFocus || address.activeFocus
    readonly property bool placed: !!weather.place.name
    property bool changing: false
    function pick(place) {
        weather.choose(place)
        field.clear()
        changing = false
        field.focus = false
    }

    contentHeight: column.implicitHeight + 56
    boundsBehavior: Flickable.StopAtBounds
    ScrollBar.vertical: ScrollBar {}

    component Text_: Label {
        Layout.fillWidth: true
        horizontalAlignment: Text.AlignLeft
        wrapMode: Text.Wrap
    }

    ColumnLayout {
        id: column
        x: 28
        y: 28
        width: root.width - 56
        spacing: 20

        RowLayout {
            Layout.fillWidth: true
            spacing: 16
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 6
                Title { Layout.fillWidth: true; text: qsTr("Weather") }
                Text_ {
                    objectName: "place"
                    visible: root.placed
                    textFormat: Text.PlainText
                    opacity: 0.75
                    text: root.placed ? [weather.place.name, weather.place.region].filter(s => !!s).join(", ") : ""
                }
            }
            Choice {
                visible: root.placed
                objectName: "units"
                options: [{ value: false, label: "°C" }, { value: true, label: "°F" }]
                value: weather.imperial
                onChosen: value => weather.imperial = value
            }
            PixelButton {
                visible: root.placed
                text: root.changing ? qsTr("Cancel") : qsTr("Change town")
                onClicked: { root.changing = !root.changing; if (root.changing) field.forceActiveFocus() }
            }
        }

        // Picking a town. What is sent where is said before anything is.
        ColumnLayout {
            visible: !root.placed || root.changing
            Layout.fillWidth: true
            spacing: 12
            Text_ {
                text: qsTr("Search sends the name to Open-Meteo. Picking a town sends its rounded position to the forecast service and to Open-Meteo for frost dates.")
            }
            RowLayout {
                Layout.fillWidth: true
                spacing: 12
                PixelField {
                    id: field
                    objectName: "town"
                    Layout.fillWidth: true
                    Layout.maximumWidth: 360
                    maximumLength: 80
                    placeholderText: qsTr("Town")
                    font.family: win.font.family
                    onAccepted: weather.search(text)
                    Keys.onEscapePressed: { focus = false; root.changing = false }
                }
                PixelButton {
                    text: qsTr("Search")
                    enabled: field.text.trim().length > 1
                    onClicked: weather.search(field.text)
                }
                PixelButton {
                    readonly property var known: weather.omarchyPlace()
                    visible: !!known.name
                    text: known.name ? qsTr("Use %1").arg(known.name) : ""
                    onClicked: root.pick(known)
                }
                Item { Layout.fillWidth: true }
            }
            Text_ {
                visible: weather.searchFailed
                text: qsTr("Town search failed. Wait a while and try again.")
            }
            Text_ { visible: weather.nothingFound; text: qsTr("No town by that name.") }
            Repeater {
                model: weather.found
                PixelButton {
                    id: result
                    required property int index
                    required property var modelData
                    objectName: "found." + index
                    flat: true
                    contentItem: Label {
                        textFormat: Text.PlainText
                        text: result.modelData.name + (result.modelData.region ? "  ·  " + result.modelData.region : "")
                        verticalAlignment: Text.AlignVCenter
                    }
                    onClicked: root.pick(modelData)
                }
            }
            PixelButton {
                visible: root.placed
                text: qsTr("Forget my town")
                flat: true
                onClicked: { root.changing = false; weather.forget() }
            }
        }

        RowLayout {
            visible: weather.problem !== ""
            Layout.fillWidth: true
            Text_ { textFormat: Text.PlainText; color: theme.colors.red || theme.foreground; text: qsTr("Couldn't get the weather. Wait a while and try again.") }
            PixelButton { visible: root.placed; text: qsTr("Try again"); onClicked: weather.refresh(true) }
        }
        Label { visible: root.placed && weather.busy && weather.days.length === 0; text: qsTr("Asking for the weather…"); opacity: 0.7 }

        Loader {
            active: root.visible && weather.days.length > 0
            visible: active
            Layout.fillWidth: true
            sourceComponent: Forecast { full: true }
        }

        Loader {
            active: root.visible && root.placed
            visible: active
            Layout.fillWidth: true
            source: "qrc:/SunToday.qml"
        }

        Loader {
            active: root.visible && weather.days.length > 0
            visible: active
            Layout.fillWidth: true
            source: "qrc:/Barometer.qml"
        }

        Radar {
            visible: root.placed && weather.radar.enabled
            Layout.fillWidth: true
        }

        PixelButton {
            id: fold
            objectName: "weatherSettings"
            checkable: true
            text: (checked ? "−  " : "+  ") + qsTr("Sources and sharing")
        }
        ColumnLayout {
            visible: fold.checked
            Layout.fillWidth: true
            spacing: 12
            Choice {
                id: providers
                objectName: "provider"
                options: ["Open-Meteo", "OpenWeather", "Pirate Weather", "NWS"].map(s => ({ value: s, label: s === "NWS" ? "National Weather Service" : s }))
                value: weather.source
                onChosen: name => {
                    secret.clear()
                    value = name
                }
            }
            Text_ {
                text: providers.value === "OpenWeather" ? qsTr("One Call 3.0 needs its own subscription. OpenWeather bills above 1,000 calls a day.")
                    : providers.value === "NWS" ? qsTr("The National Weather Service covers US towns only.")
                    : providers.value === "Open-Meteo" ? qsTr("Open-Meteo is free without a key. Enter a customer key for the paid service.")
                    : qsTr("Pirate Weather needs a key.")
            }
            RowLayout {
                PixelField {
                    id: secret
                    objectName: "weatherKey"
                    visible: providers.value !== "NWS"
                    echoMode: TextInput.Password
                    passwordMaskDelay: 0
                    maximumLength: 256
                    placeholderText: qsTr("Key")
                    Layout.fillWidth: true
                }
                PixelButton {
                    objectName: "useProvider"
                    enabled: root.placed && !weather.busy && (secret.text.trim() !== "" || ["Open-Meteo", "NWS"].includes(providers.value))
                    text: secret.text.trim() ? qsTr("Test") : qsTr("Use this source")
                    onClicked: {
                        weather.useSource(providers.value, secret.text.trim())
                        secret.clear()
                    }
                }
            }
            Text_ {
                visible: secret.visible
                text: qsTr("Test asks once for this town. If it works, the app saves the key and uses this source.")
                opacity: 0.75
            }
            Text_ {
                visible: weather.temporaryKey
                text: qsTr("The desktop has no keyring Almanac can use (secret-tool), so the key is only kept until you close the app.")
            }
            Text_ {
                visible: text !== ""
                text: weather.notice || weather.problem
                color: theme.accent
            }
            PixelSwitch {
                objectName: "enableRadar"
                text: qsTr("Rain radar from RainViewer")
                checked: weather.radar.enabled
                onToggled: weather.radar.enabled = checked
            }
            PixelSwitch {
                objectName: "shareWeather"
                text: qsTr("Save the forecast for other apps")
                checked: weather.sharing
                onToggled: weather.sharing = checked
            }
            PixelButton {
                visible: backend.omarchy
                text: qsTr("Use this town for Omarchy's weather too")
                enabled: !!weather.place.country
                onClicked: weather.shareTown()
            }
            RowLayout {
                PixelField {
                    id: site
                    placeholderText: qsTr("Site name")
                    maximumLength: 60
                }
                PixelField {
                    id: address
                    placeholderText: "https://"
                    Layout.fillWidth: true
                }
                PixelButton {
                    text: qsTr("Add site")
                    onClicked: {
                        invalid.visible = !weather.addSite(site.text, address.text)
                        if (!invalid.visible) {
                            site.clear()
                            address.clear()
                        }
                    }
                }
            }
            Text_ {
                id: invalid
                visible: false
                text: qsTr("Enter a name and an https address.")
            }
        }

        Title {
            small: true
            text: qsTr("Weather sites")
        }
        Flow {
            Layout.fillWidth: true
            spacing: 8
            Repeater {
                model: [{ name: "Pivotal Weather", url: "https://www.pivotalweather.com" },
                        { name: "Windy", url: "https://www.windy.com" },
                        { name: "National Weather Service", url: "https://www.weather.gov" }].concat(weather.sites)
                Row {
                    id: entry
                    required property int index
                    required property var modelData
                    PixelButton {
                        text: entry.modelData.name
                        onClicked: if (entry.modelData.url.startsWith("https://")) Qt.openUrlExternally(entry.modelData.url)
                    }
                    PixelButton {
                        visible: fold.checked && entry.index >= 3
                        text: qsTr("Remove")
                        flat: true
                        onClicked: weather.removeSite(entry.index - 3)
                    }
                }
            }
        }
        Text_ {
            readonly property var credit: ({ "Open-Meteo": ["Open-Meteo.com", "https://open-meteo.com/", ", CC BY 4.0"], "OpenWeather": ["OpenWeather", "https://openweathermap.org/", ""],
                "Pirate Weather": ["Pirate Weather", "https://pirateweather.net/", ""], "NWS": ["National Weather Service", "https://www.weather.gov/", ""] })[weather.source]
            visible: root.placed
            opacity: 0.65
            font.pixelSize: 12
            textFormat: Text.StyledText
            linkColor: theme.accent
            text: qsTr("Weather data by %1").arg('<a href="' + credit[1] + '">' + credit[0] + '</a>') + credit[2]
            onLinkActivated: link => Qt.openUrlExternally(link)
        }
    }
}
