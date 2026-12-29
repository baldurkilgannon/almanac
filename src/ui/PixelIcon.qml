import QtQuick
import QtQuick.Shapes
import QtQuick.Window
import "LineIcons.js" as LineIcons
import "Pixels.js" as Pixels

// One of the pictures on the sheet. Its pixels are kept whole on the screen, so
// it stays crisp, unless that would leave it much too small.
Item {
    id: root

    property string picture
    // Set, it is drawn in lines instead where the set has it.
    property bool lines: look.linePictures
    readonly property string drawing: lines && LineIcons.PATHS[picture] || ""
    property color ink: theme.foreground
    readonly property int index: Pixels.NAMES.indexOf(picture)
    readonly property real side: Math.min(width, height)
    readonly property real whole: Math.floor(side * Screen.devicePixelRatio / Pixels.SIZE) * Pixels.SIZE / Screen.devicePixelRatio

    implicitWidth: 32
    implicitHeight: 32

    Image {
        anchors.centerIn: parent
        width: root.whole < root.side * 0.6 ? root.side : root.whole
        height: width
        visible: root.index >= 0 && root.drawing === ""
        source: "qrc:/pixels.png"
        sourceClipRect: Qt.rect(Math.max(0, root.index) % 8 * Pixels.SIZE, Math.floor(Math.max(0, root.index) / 8) * Pixels.SIZE, Pixels.SIZE, Pixels.SIZE)
        // Too small for whole pixels, it is scaled down evenly instead.
        smooth: root.whole < root.side * 0.6
        mipmap: smooth
    }
    Loader {
        active: root.drawing !== ""
        anchors.centerIn: parent
        width: 24
        height: 24
        scale: root.side / 28
        sourceComponent: Shape {
            preferredRendererType: Shape.CurveRenderer
            ShapePath {
                fillColor: "transparent"
                strokeColor: root.ink
                strokeWidth: 1.5
                capStyle: ShapePath.RoundCap
                joinStyle: ShapePath.RoundJoin
                PathSvg { path: root.drawing }
            }
        }
    }
}
