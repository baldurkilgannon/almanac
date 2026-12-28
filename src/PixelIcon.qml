import QtQuick
import "Pixels.js" as Pixels

// One of the pictures in Pixels.js, in whole pixels, so it stays crisp.
Canvas {
    id: root

    property string picture
    readonly property int block: Math.max(1, Math.floor(width / 16))

    implicitWidth: 32
    implicitHeight: 32
    onWidthChanged: requestPaint()
    onPictureChanged: requestPaint()
    onPaint: {
        const ctx = getContext("2d"), left = Math.floor((width - block * 16) / 2), top = Math.floor((height - block * 16) / 2)
        ctx.reset()
        ;(Pixels.PICTURES[picture] || []).forEach((row, y) => {
            for (let x = 0; x < 16; ++x)
                if (row[x] !== " ") {
                    ctx.fillStyle = Pixels.COLORS[row[x]]
                    ctx.fillRect(left + x * block, top + y * block, block, block)
                }
        })
    }
}
