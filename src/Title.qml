import QtQuick
import QtQuick.Controls

// A heading in the title font. Manaspace has no accented letters or other
// alphabets (it shows some as blanks), so a heading that needs them takes the
// text's font. The Fell types are small for their size, so they are set larger.
Label {
    property bool small: false
    readonly property bool plain: look.titleFont !== "Manaspace" || /^[\x20-\x7e]*$/.test(text)
    font.family: plain ? look.titleFont : win.font.family
    font.pixelSize: Math.round((small ? 16 : 24) * (plain && { "IM FELL English": 1.35, "VT323": 1.3, "EB Garamond": 1.2 }[look.titleFont] || 1))
    horizontalAlignment: Text.AlignLeft
    wrapMode: Text.Wrap
}
