import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ColumnLayout {
    id: root
    readonly property var radar: weather.radar
    readonly property bool viewing: visible && win.foreground
    readonly property var frames: radar.frames
    property int index: 0
    readonly property var frame: frames[index]
    onViewingChanged: weather.radar.view(viewing)
    onFramesChanged: index = Math.max(0, frames.length - 1)
    spacing: 10

    Title {
        small: true
        text: qsTr("Rain radar")
    }
    RowLayout {
        spacing: 18
        Panel {
            Layout.preferredWidth: 284
            Layout.preferredHeight: 284
            color: "#192d34"
            density: 0
            Item {
                width: 256
                height: 256
                anchors.centerIn: parent
                clip: true
                Repeater {
                    model: root.frame ? root.frame.tiles : []
                    Image {
                        required property var modelData
                        source: modelData.url
                        x: Math.round(modelData.x)
                        y: Math.round(modelData.y)
                        smooth: false
                    }
                }
                Repeater {
                    model: [96, 192]
                    Rectangle {
                        required property int modelData
                        anchors.centerIn: parent
                        width: modelData
                        height: width
                        radius: width / 2
                        color: "transparent"
                        border.color: "#89c1dfcd"
                    }
                }
                Repeater {
                    model: [qsTr("N"), qsTr("E"), qsTr("S"), qsTr("W")]
                    Label {
                        required property string modelData
                        required property int index
                        x: [128, 242, 128, 14][index] - width / 2
                        y: [14, 128, 242, 128][index] - height / 2
                        color: "#d2e1c5"
                        text: modelData
                        style: Text.Outline
                        styleColor: "#192d34"
                    }
                }
                Rectangle {
                    width: 10
                    height: 10
                    anchors.centerIn: parent
                    color: "#ffcf8b"
                    border.width: 2
                    border.color: "#16242a"
                }
            }
        }
        ColumnLayout {
            Layout.fillWidth: true
            spacing: 12
            Label {
                textFormat: Text.PlainText
                text: weather.place.name || ""
            }
            Label {
                text: root.frame ? weather.clock(root.frame.time + (weather.now.offset || 0) * 1000)
                    : root.radar.failed ? qsTr("Radar unavailable") : qsTr("Loading radar…")
            }
            Label {
                visible: !!root.frame
                readonly property real km: root.radar.km * 48 / 256
                text: weather.imperial ? qsTr("Rings every %1 miles").arg(Math.round(km / 1.609344)) : qsTr("Rings every %1 km").arg(Math.round(km))
                opacity: 0.75
            }
            PixelSlider {
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                from: 0
                to: Math.max(1, root.frames.length - 1)
                enabled: root.frames.length > 1
                value: root.index
                // The slider holds the value to its old end if that is set later.
                onToChanged: value = Qt.binding(() => root.index)
                stepSize: 1
                onMoved: {
                    play.checked = false
                    root.index = Math.round(value)
                }
            }
            PixelButton {
                id: play
                enabled: root.frames.length > 1
                checkable: true
                text: checked ? qsTr("Pause") : qsTr("Play")
            }
            Timer {
                running: root.viewing && play.checked && play.enabled
                interval: 800
                repeat: true
                onTriggered: root.index = (root.index + 1) % root.frames.length
            }
            Label {
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                horizontalAlignment: Text.AlignLeft
                wrapMode: Text.Wrap
                opacity: 0.65
                font.pixelSize: 12
                textFormat: Text.StyledText
                linkColor: theme.accent
                text: qsTr("Weather data by %1").arg('<a href="https://www.rainviewer.com/">RainViewer</a>')
                onLinkActivated: link => Qt.openUrlExternally(link)
            }
        }
    }
}
