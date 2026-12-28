import QtQuick

// A weather picture in twelve by twelve pixels. y is the sun's color, w the
// cloud's, b rain, o lightning.
Canvas {
    id: root

    property string picture: "cloud"
    readonly property color ink: theme.foreground
    readonly property var drawings: ({
        sun: ["     yy     ", " y        y ", "    yyyy    ", "   yyyyyy   ", "  yyyyyyyy  ", "y yyyyyyyy y", "y yyyyyyyy y", "  yyyyyyyy  ", "   yyyyyy   ", "    yyyy    ", " y        y ", "     yy     "],
        partly: ["      y     ", "   y     y  ", "     yyy    ", "    yyyyy   ", "  y yyyyyy y", "   wwwyyyy  ", "  wwwwwyy   ", " wwwwwwwww  ", "wwwwwwwwwww ", "wwwwwwwwwwww", " wwwwwwwwww ", "            "],
        cloud: ["            ", "            ", "    wwww    ", "   wwwwww   ", "  wwwwwwww  ", " wwwwwwwwww ", "wwwwwwwwwwww", "wwwwwwwwwwww", " wwwwwwwwww ", "            ", "            ", "            "],
        fog: ["            ", "  wwwwwwww  ", "            ", "wwwwwwwww   ", "            ", "   wwwwwwwww", "            ", "wwwwwwwwww  ", "            ", "  wwwwwwwww ", "            ", "            "],
        rain: ["    wwww    ", "   wwwwww   ", "  wwwwwwww  ", " wwwwwwwwww ", "wwwwwwwwwwww", " wwwwwwwwww ", "            ", "  b  b  b   ", "  b  b  b   ", "            ", " b  b  b    ", " b  b  b    "],
        snow: ["    wwww    ", "   wwwwww   ", "  wwwwwwww  ", " wwwwwwwwww ", "wwwwwwwwwwww", " wwwwwwwwww ", "            ", "  w   w   w ", "            ", "    w   w   ", "            ", "  w   w   w "],
        storm: ["    wwww    ", "   wwwwww   ", "  wwwwwwww  ", " wwwwwwwwww ", "wwwwwwwwwwww", " wwwwwwwwww ", "     ooo    ", "    ooo     ", "   ooooo    ", "     oo     ", "    oo      ", "    o       "]
    })

    width: 36
    height: 36
    onPictureChanged: requestPaint()
    onInkChanged: requestPaint()
    onPaint: {
        const ctx = getContext("2d"), size = Math.floor(width / 12)
        ctx.reset()
        const colors = { y: "#d0a84a", w: Qt.alpha(ink, 0.75), b: "#5f9fd0", o: "#d0a84a" }
        drawings[picture].forEach((row, y) => {
            for (let x = 0; x < 12; ++x)
                if (colors[row[x]]) {
                    ctx.fillStyle = colors[row[x]]
                    ctx.fillRect(x * size, y * size, size, size)
                }
        })
    }
}
