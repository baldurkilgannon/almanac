import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ColumnLayout {
    id: root

    required property var entry
    readonly property bool localAnimal: !!entry && entry.group === "animal" && entry.key === ""
    readonly property string title: entry && (entry.plant || (entry.group === "animal" && entry.key)) ? entry.pictureTitle || entry.wiki : ""
    readonly property string requested: !visible ? "" : localAnimal ? (entry.photo?.url ? "photo:" + entry.photo.url : "")
        : title && (once || look.alwaysPictures) ? "wiki:" + title : ""
    property bool once: false
    property string article
    property bool failed: false

    visible: localAnimal || title !== ""
    spacing: 6
    onTitleChanged: once = false
    onVisibleChanged: if (!visible) once = false
    onRequestedChanged: {
        image.source = ""
        article = ""
        failed = false
        // Let a change of entry and its visibility settle together.
        Qt.callLater(load)
    }
    function load() {
        if (requested) photos.show(requested)
    }
    Connections {
        target: photos
        function onReady(key, source, link) {
            if (key !== root.requested) return
            root.article = source ? link : ""
            root.failed = !source
            image.source = source
        }
    }

    Flow {
        Layout.fillWidth: true
        Layout.preferredHeight: implicitHeight
        spacing: 8
        visible: !root.localAnimal
        PixelButton {
            objectName: "showPicture"
            text: qsTr("Show a picture")
            enabled: !root.requested
            onClicked: root.once = true
        }
        PixelSwitch {
            objectName: "alwaysPictures"
            text: qsTr("Always show pictures")
            checked: look.alwaysPictures
            onToggled: look.alwaysPictures = checked
        }
    }
    Label {
        visible: !root.localAnimal
        Layout.fillWidth: true
        wrapMode: Text.Wrap
        font.pixelSize: 12
        opacity: 0.75
        text: qsTr("Asks Wikipedia for a picture.")
    }
    Panel {
        Layout.fillWidth: true
        Layout.preferredHeight: 192
        visible: root.localAnimal || !!root.requested
        density: 0
        edge: Qt.alpha(theme.accent, 0.4)
        Image {
            id: image
            objectName: "entryPhoto"
            anchors.fill: parent
            anchors.margins: 6
            fillMode: Image.PreserveAspectFit
            smooth: true
            cache: false
        }
        Label {
            anchors.centerIn: parent
            visible: image.status !== Image.Ready
            opacity: 0.65
            text: root.failed || image.status === Image.Error || (root.localAnimal && root.entry.photo && !root.requested)
                ? qsTr("No picture available.") : qsTr("Looking…")
        }
    }
    Label {
        Layout.fillWidth: true
        objectName: "photoCredit"
        Layout.minimumHeight: 18
        visible: root.localAnimal || !!root.requested
        wrapMode: Text.Wrap
        horizontalAlignment: Text.AlignHCenter
        font.pixelSize: 12
        textFormat: Text.PlainText
        text: image.status !== Image.Ready ? "" : root.article ? qsTr("Wikimedia Commons") : root.entry?.photo?.credit || ""
        font.underline: !!root.article
        color: root.article ? theme.accent : theme.foreground
        TapHandler {
            enabled: !!root.article
            onTapped: Qt.openUrlExternally(root.article)
        }
    }
}
