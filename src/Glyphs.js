.pragma library

// The signs' and planets' own characters, from Noto Sans Symbols. The font is
// named outright, and the signs carry the mark that asks for text (FE0E), or
// they come out as color emoji.
var SIGNS = ["\u2648\uFE0E", "\u2649\uFE0E", "\u264A\uFE0E", "\u264B\uFE0E", "\u264C\uFE0E", "\u264D\uFE0E", "\u264E\uFE0E", "\u264F\uFE0E", "\u2650\uFE0E", "\u2651\uFE0E", "\u2652\uFE0E", "\u2653\uFE0E"]
var BODY = { Sun: "\u2609", Moon: "\u263D", Mercury: "\u263F", Venus: "\u2640", Mars: "\u2642", Jupiter: "\u2643", Saturn: "\u2644", Uranus: "\u2645", Neptune: "\u2646", Pluto: "\u2647" }
var FONT = "Noto Sans Symbols"
function bodyFont(body) { return body === "Sun" ? "Noto Sans Math" : FONT }
