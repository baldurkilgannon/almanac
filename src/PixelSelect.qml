import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material

// A list that drops down. options: [{ value, label, group, family }], those of
// one group together; each label is in its own font.
ComboBox {
    id: root

    property var options: []
    property var value
    signal chosen(var value)

    model: options
    textRole: "label"
    currentIndex: options.findIndex(o => o.value === value)
    onActivated: index => {
        root.chosen(options[index].value)
        currentIndex = Qt.binding(() => options.findIndex(o => o.value === value))
    }
    implicitWidth: 300
    implicitHeight: 44
    background: Panel {
        color: root.hovered || root.visualFocus ? theme.colors.selection : theme.colors.lighter_background || theme.background
        edge: root.visualFocus || root.popup.visible ? theme.accent : Qt.alpha(theme.foreground, 0.28)
    }
    contentItem: Label {
        leftPadding: 14
        rightPadding: 14
        text: root.displayText
        font.family: root.options[root.currentIndex] && root.options[root.currentIndex].family || root.font.family
        font.pixelSize: 16
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }
    delegate: ItemDelegate {
        id: option
        required property int index
        required property var modelData
        readonly property bool first: index === 0 || root.options[index - 1].group !== modelData.group
        objectName: root.objectName + "." + modelData.value
        width: ListView.view.width
        height: first ? 62 : 36
        padding: 0
        horizontalPadding: 0
        verticalPadding: 0
        highlighted: root.highlightedIndex === index
        background: Item {
            Panel {
                width: parent.width
                height: 36
                anchors.bottom: parent.bottom
                color: option.highlighted ? theme.colors.selection : "transparent"
            }
        }
        contentItem: Item {
            Label {
                visible: option.first
                x: 14
                y: 6
                text: option.modelData.group
                font.pixelSize: 12
                color: theme.accent
            }
            Label {
                x: 14
                width: parent.width - 28
                height: 36
                anchors.bottom: parent.bottom
                verticalAlignment: Text.AlignVCenter
                elide: Text.ElideRight
                text: option.modelData.label
                color: root.currentIndex === option.index ? theme.accent : theme.foreground
                font.family: option.modelData.family
                font.pixelSize: 16
            }
        }
    }
    popup: Popup {
        y: root.height + 2
        width: root.width
        height: Math.min(contentItem.implicitHeight + 12, 420)
        padding: 6
        // Popups lie outside the enlarged window.
        scale: look.zoom
        transformOrigin: Popup.TopLeft
        enter: Transition {}
        exit: Transition {}
        background: Panel { color: theme.background; edge: theme.accent }
        contentItem: ListView {
            clip: true
            implicitHeight: contentHeight
            model: root.popup.visible ? root.delegateModel : null
            currentIndex: root.highlightedIndex
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.vertical: ScrollBar {}
        }
    }
}
