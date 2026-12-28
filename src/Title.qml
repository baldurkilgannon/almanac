import QtQuick
import QtQuick.Controls

// A heading in Manaspace. That font has no accented letters or other alphabets
// (it shows some as blanks), so a heading that needs them takes the text's font.
Label {
    readonly property bool plain: /^[\x20-\x7e]*$/.test(text)
    font.family: plain ? "Manaspace" : win.font.family
    font.pixelSize: 24
    horizontalAlignment: Text.AlignLeft
    wrapMode: Text.Wrap
}
