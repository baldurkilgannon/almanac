import QtQuick
import QtQuick.Controls

Label {
    horizontalAlignment: Text.AlignLeft
    wrapMode: Text.Wrap
    opacity: 0.65
    font.pixelSize: 12
    textFormat: Text.StyledText
    linkColor: theme.accent
    text: qsTr("Weather data by %1").arg('<a href="https://www.rainviewer.com/">RainViewer</a>') + " · "
        + qsTr("Map: %1").arg('<a href="https://www.naturalearthdata.com/">Natural Earth</a>')
    onLinkActivated: link => Qt.openUrlExternally(link)
}
