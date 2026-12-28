.pragma library

// The small pictures, in pixels: one letter a pixel, a space for none.
var COLORS = {
    y: "#e8b84a", Y: "#c08a2a", r: "#d9604c", R: "#a84438", g: "#7fb35a", G: "#4f8a45", b: "#5f9fd0", B: "#3f73a8",
    v: "#8a6cc0", V: "#5f4796", p: "#e59aa8", o: "#e0843c", O: "#b8602a", n: "#a4744a", N: "#74502f", t: "#e0c49a",
    w: "#f2ede0", s: "#9aa0aa", S: "#6a707c", x: "#23222c", X: "#4a4960"
}

var PICTURES = {
    almanac: [
        "       yy       ", "  y    yy    y  ", "   y        y   ", "     yyyyyy     ", "    yyyyyyyy    ", "   yyyyyyyyyy   ", "   yyxyyyyxyy   ", "yy yyxyyyyxyy yy",
        "yy yppyyyyppy yy", "   yyyxyyxyyy   ", "    yyyxxyyy    ", "     yyyyyy     ", "   y        y   ", "  y    yy    y  ", "       yy       ", "                "],
    garden: [
        "                ", "  ggg      ggg  ", " ggggg    ggggg ", " gGgggg  ggggGg ", " ggGGggggggGGgg ", "  ggggGggGgggg  ", "    gg GG gg    ", "       GG       ",
        "       GG       ", "   oooooooooo   ", "   oooooooooo   ", "    OOOOOOOO    ", "    oooooooo    ", "    oooooooo    ", "     oooooo     ", "     oooooo     "],
    animals: [
        "                ", "     nnnnn      ", "    nnnnnnn     ", "   nnnnnxnnn    ", "   nnnnnnnnnyy  ", "  nnnnnnrrrry   ", " nnnnnnrrrrrr   ", "nnnNNnnrrrrrr   ",
        "nnNNNNnrrrrrr   ", "n nNNNNrrrrr    ", "   nNNnwwwrr    ", "    nnwwwww     ", "      wwww      ", "      y y       ", "      y y       ", "     yy yy      "],
    tarot: [
        "   wwwwwwwwww   ", "   wvvvvvvvvw   ", "   wvpvvvvpvw   ", "   wvvvvvvvvw   ", "   wvvvyyvvvw   ", "   wvvvyyvvvw   ", "   wvyyyyyyvw   ", "   wvvyyyyvvw   ",
        "   wvvyyyyvvw   ", "   wvyyvvyyvw   ", "   wvvvvvvvvw   ", "   wvvvvvvvvw   ", "   wvpvvvvpvw   ", "   wvvvvvvvvw   ", "   wwwwwwwwww   ", "                "],
    charts: [
        "     bbbbbb     ", "   bbB    Bbb   ", "  bB   BB   Bb  ", " bB    yy    Bb ", " b     yy     b ", "bB    bbbb    Bb", "b    b   rb    b", "bBpp b  r b BBBb",
        "bBpp b r  b BBBb", "b    br   b    b", "bB    bbbb    Bb", " b     gg     b ", " bB    gg    Bb ", "  bB   BB   Bb  ", "   bbB    Bbb   ", "     bbbbbb     "],
    horoscope: [
        "     vvvvvv     ", "   vvvvvvvvvv   ", "  vvwwvvvvvvvv  ", "  vwwvvvvyvvvv  ", " vvwvvvvvyvvvvv ", " vvvvvvyyyyyvvv ", " vvvvvvvyyyvvvv ", " vvvvvvvyvyvvvv ",
        " vvyvvvvvvvvvvv ", "  vvvvvvvvvvVv  ", "  vvvvvvvvvVVv  ", "   vvvvvvVVvv   ", "    YYYYYYYY    ", "   yyyyyyyyyy   ", "  yyyyyyyyyyyy  ", "                "],
    moon: [
        "     yyyyy      ", "   yyyyyy       ", "  yyyyyy    w   ", " yyyyyy    www  ", " yyyyy      w   ", "yyyyyy          ", "yyyyxy          ", "yyyxxyy         ",
        "yyyyyyyy        ", "yyppyyyyy     y ", "yyppyyyyyyyyyyy ", " yyyyyyyyyyyyy  ", " yyyyyyyyyyyyy  ", "  yyyyyyyyyyy   ", "    yyyyyyy     ", "                "],
    sky: [
        " y         BBB  ", "yyy      BBbbbB ", " y     bbBbbbbB ", "     ssbbBbbbB  ", "   sssSsbbBBB   ", "  wsssSsbb      ", "  wsssSss       ", "   sssss        ",
        "      nn      y ", "      nn        ", "     nNNn       ", "     n  n    w  ", "    nn  nn  www ", "    n    n   w  ", "   nn    nn     ", "   n      n     "],
    dictionary: [
        "                ", "  RrrrrrrrrrrR  ", " RrrrrrrrrrrrrR ", " Rrryyyyyyyyrr R", " Rrryrrrrrryrr R", " Rrryryyyyryrr R", " Rrryrrrrrryrr R", " Rrryyyyyyyyrr R",
        " Rrrrrrrrrrrrr R", " Rrrrrrrrrrrrr R", " Rrrrrrrrrrrrr R", " RwwwwwwwwwwwwwR", " Rwssssssssssss ", " RwwwwwwwwwwwwwR", "  RRRRRRRRRRRRRR", "                "],
    look: [
        "                ", "     tttttt     ", "   tttttttttt   ", "  ttrrtttbbttt  ", " tttrrtttbbtttt ", " tttttttttttttt ", "tttttttttttttggt", "tyyttttttttttggt",
        "tyyttttttttttttt", "tttttttt    ttt ", "tttttttt        ", "ttvvtttt        ", " tvvttttt       ", " ttttttttt      ", "   ttttttt      ", "     ttt        "],

    // Birds and animals.
    owl: [
        "                ", "  nn        nn  ", "  nnn      nnn  ", "  nnnnnnnnnnnn  ", "  nwwwnnnnwwwn  ", "  wwxxwnnwxxww  ", "  wwxxwyywxxww  ", "  nwwwnyynwwwn  ",
        "  nnnnnyynnnnn  ", " NnnttttttttnnN ", " NnttNttNttttnN ", " NntttNttNtttnN ", " NnttNttNttttnN ", "  NnttttttttnN  ", "   nnyynnyynn   ", "     yy  yy     "],
    hawk: [
        "                ", "      NNNN      ", "     NNNNNN     ", "    NNNNxNNN    ", "    NNNNNNNyy   ", "   NNNtttttxy   ", "   NNtttttt     ", "  NNNtntntt     ",
        "  NNNttttttt    ", " NNNNtntntnt    ", " NNNNtttttt     ", " NNNNNtttt      ", "NNN NNttt       ", "RRR   yy yy     ", "RRR  nnnnnnnnnn ", "RR              "],
    duck: [
        "                ", "     GGGG       ", "    GGGGGG      ", "    GGGxGG      ", "    GGGGGGyyy   ", "    GGGGGGyy    ", "     wwww       ", " n   nnnnn      ",
        " nssnnnnnnnnss  ", " nsssssssssssss ", " nssSSSSSSsssss ", "  sssSSSSsssss  ", "   ssssssssss   ", "b bbb bbbb bbb b", " b   b    b   b ", "                "],
    squirrel: [
        "   nnn          ", "  nnnnn     n n ", " nnntnnn    nnn ", " nnttnnn   nnnnn", " nntnnnn   nnxnn", " nntnn     nnnnx", " nntnn    nnntt ", " nnttnn  nnntt  ",
        "  nnttnnnnnttnN ", "  nnntnnnnnttNN ", "   nnnnnnnntt   ", "    nnnnnnntt   ", "     nnnnnntt   ", "     nnnnnnn    ", "     nnnnnnnn   ", "                "],
    deer: [
        "  N  N    N  N  ", "  N NN    NN N  ", "   NN      NN   ", "    NN    NN    ", "  nn nnnnnn nn  ", "  nnnnnnnnnnnn  ", "    nxnnnnxn    ", "    nnnnnnnn    ",
        "    nnnttnnn    ", "     ntxxtn     ", "      tttt      ", "    nnnttnnn    ", "   nnnnttnnnn   ", "  nnwnnttnnwnn  ", "  nnnnnttnnnnn  ", "  nnnwnttnwnnn  "],
    rabbit: [
        "    tt   tt     ", "   tptt ttpt    ", "   tppt tppt    ", "   tppt tppt    ", "   tppt tppt    ", "    tttttttt    ", "   tttttttttt   ", "   ttxttttxtt   ",
        "   ttxttttxtt   ", "   tpttpptt pt  ", "    tttttttt    ", "   tttwwwwttt   ", "  tttwwwwwwttt  ", "  tttwwwwwwttt  ", "   tttwwwwttt   ", "   www    www   "],
    fox: [
        "                ", " oo          oo ", " oxo        oxo ", " oxoo      ooxo ", " oooooooooooooo ", " oooooooooooooo ", " oooxooooooxooo ", " ooxxooooooxxoo ",
        " wwoooooooooooww", " wwwooooooooowww", "  wwwwooooowwww ", "   wwwwwwwwwww  ", "     wwwxwww    ", "       www      ", "                ", "                "],
    bat: [
        "                ", "                ", "      V  V      ", "V     VVVV     V", "VV   VVVVVV   VV", "VVV  VyVVyV  VVV", "VVVVVVVVVVVVVVVV", "VVVVVVVwwVVVVVVV",
        " VVVVVVVVVVVVVV ", " VV VVVVVVVV VV ", " V   VVVVVV   V ", "      VVVV      ", "      V  V      ", "                ", "                ", "                "],
    frog: [
        "                ", "   ggg    ggg   ", "  gwwwg  gwwwg  ", "  gwxwggggwxwg  ", "  gwwwggggwwwg  ", "  gggggggggggg  ", " gggggggggggggg ", " gGggggggggggGg ",
        " ggGGGGGGGGGGgg ", "  gggwwwwwwggg  ", " gggwwwwwwwwggg ", "ggggwwwwwwwwgggg", "ggGggwwwwwwggGgg", " gGgggggggggGg  ", "ggg gg    gg ggg", "                "],
    snake: [
        "                ", "      gggg      ", "     gggggg     ", "     gxggxg     ", "     gggggg     ", "      gggg      ", "       rr       ", "      ggg       ",
        "     gyg        ", "    ggg         ", "    gygggggg    ", "     gggygggyg  ", "  gggggggggggg  ", " gygggyggggyg   ", "  gggggygggg    ", "                "],
    turtle: [
        "                ", "                ", "                ", "      GGGGG     ", "    GGgGgGgGG   ", "   GgggGggGggG  ", "  GgGGgGgGgGgG  ", "  GgggGgggGggGgg",
        " GGGGGGGGGGGGgxg", " tttttttttttttgg", " gggttttttttgggg", "  gg gg   gg gg ", "  gg gg   gg gg ", "                ", "                ", "                "],
    lizard: [
        "                ", "         ggg    ", "        gxggg   ", "        ggggg   ", "         ggg    ", "    gg   ggg gg ", "     gg gGGg g  ", "      gggGGggg  ",
        "        gGGg    ", "        gGGg    ", "     gggggGgg   ", "     g  ggg gg  ", "    gg   gg     ", "         gg     ", "  g     gg      ", "   ggggggg      "],
    bee: [
        "                ", "                ", "    www  www    ", "   wwwwwwwwww   ", "   wwwwwwwwww   ", "    wwwwwwww    ", "   XyyXXyyXXyy  ", "  XyyyXXyyXXyyy ",
        "XXXyyyXXyyXXyxy ", "  XyyyXXyyXXyyy ", "   XyyXXyyXXpy  ", "    yyXXyyXXy   ", "                ", "                ", "                ", "                "],
    butterfly: [
        "                ", "     X    X     ", "      X  X      ", "  bbb  XX  bbb  ", " bbbbb XX bbbbb ", " bwwbbbXXbbbwwb ", " bwwbbbXXbbbwwb ", " bbbbbbXXbbbbbb ",
        "  bbbbbXXbbbbb  ", "    vvvXXvvv    ", "   vvyvXXvyvv   ", "   vvvvXXvvvv   ", "    vvv  vvv    ", "                ", "                ", "                "],
    beetle: [
        "                ", "     X    X     ", "      X  X      ", "     XXXXXX     ", "    XXwXXwXX    ", "    rrrXXrrr    ", "   rrrrXXrrrr   ", "  XrXXrXXrXXrX  ",
        "  rrXXrXXrXXrr  ", " XrrrrrXXrrrrrX ", "  rrrXrXXrXrrr  ", "  XrrrrXXrrrrX  ", "   rXXrXXrXXr   ", "    rrrXXrrr    ", "     rrXXrr     ", "                "],
    paw: [
        "                ", "     nn  nn     ", "    nnnnnnnn    ", "    nnnnnnnn    ", " nn nnnnnnnn nn ", "nnnn nn  nn nnnn", "nnnn        nnnn", " nn  nnnnnn  nn ",
        "    nnnnnnnn    ", "   nnnnnnnnnn   ", "  nnnnnnnnnnnn  ", "  nnnnnnnnnnnn  ", "  nnnnnnnnnnnn  ", "   nnnn  nnnn   ", "                ", "                "],
    hedgehog: [
        "                ", "                ", "                ", "      N N N N   ", "     NnNnNnNnN  ", "   NNnNnNnNnNnN ", "   nNnNnNnNnNnN ", "  ttnNnNnNnNnNnN",
        " tttnnNnNnNnNnN ", " txttnnNnNnNnNnN", "xtttttnnnnnnnnN ", " tttttttttttttN ", "  tttttttttttt  ", "   tt      tt   ", "                ", "                "]
}

// The same shapes in other colors.
function repaint(from, colors) { return PICTURES[from].map(function (row) { return row.replace(/[a-zA-Z]/g, function (c) { return colors[c] || c }) }) }
PICTURES.sparrow = repaint("animals", { r: "t", N: "N" })
PICTURES.crow = repaint("animals", { n: "X", N: "x", r: "X", w: "X", y: "S", x: "w" })
PICTURES.blueBird = repaint("animals", { n: "b", N: "B", r: "o" })
PICTURES.redBird = repaint("animals", { n: "r", N: "R", w: "r", y: "o" })
PICTURES.yellowBird = repaint("animals", { n: "y", N: "S", r: "y" })
PICTURES.whiteBird = repaint("animals", { n: "w", N: "s", r: "w", y: "o" })
PICTURES.grayBird = repaint("animals", { n: "s", N: "S", r: "w" })
PICTURES.greenBird = repaint("animals", { n: "g", N: "G", r: "p" })
PICTURES.goose = repaint("duck", { G: "X", s: "n", S: "N", n: "N" })
PICTURES.swan = repaint("duck", { G: "w", n: "w", s: "w", S: "s", y: "o" })
PICTURES.coyote = repaint("fox", { o: "n" })
PICTURES.cricket = repaint("beetle", { r: "G", X: "g" })

// Which picture suits an animal, by its English name, then by its class.
var KINDS = [
    ["owl", /\bowls?\b|owlet/], ["hawk", /hawk|eagle|falcon|kestrel|\bkite\b|vulture|osprey|harrier|buzzard|merlin/],
    ["goose", /goose|geese|\bbrant\b/], ["swan", /\bswan\b/], ["greenBird", /hummingbird|parakeet|greenfinch|bee-eater/],
    ["duck", /duck|mallard|teal|wigeon|grebe|\bcoot\b|merganser|shoveler|pintail|bufflehead|gadwall|scaup|goldeneye|pochard|\bloon\b/],
    ["crow", /\bcrows?\b|raven|blackbird|grackle|starling|phoebe|cormorant|\brook\b|jackdaw|magpie|cowbird/], ["blueBird", /bluebird|blue jay|scrub-jay|steller|\bjay\b|swallow|kingfisher|martin|blue tit|bunting/],
    ["redBird", /cardinal|house finch|tanager|bullfinch|crossbill|redpoll/], ["yellowBird", /goldfinch|warbler|great tit|oriole|yellow[- ]|yellowthroat|yellowhammer|siskin|kinglet/],
    ["whiteBird", /gull|egret|tern\b|stork|ibis|pelican|white heron/], ["grayBird", /dove|pigeon|mockingbird|heron|crane|cuckoo|titmouse|shrike|chickadee|nuthatch|junco/], ["animals", /robin/],
    ["squirrel", /squirrel|chipmunk/], ["deer", /deer|\belk\b|moose|reindeer|caribou|pronghorn/], ["rabbit", /rabbit|\bhares?\b|cottontail/],
    ["coyote", /coyote|\bwolf\b|jackal/], ["fox", /\bfox\b/], ["bat", /\bbats?\b|pipistrelle/], ["hedgehog", /hedgehog|porcupine/],
    ["snake", /snake|racer|viper|adder|python|\bboa\b|cobra/], ["turtle", /turtle|tortoise|slider|terrapin|cooter/],
    ["bee", /\bbees?\b|bumble|wasp|hornet|yellowjacket|hoverfl/],
    ["cricket", /cricket|grasshopper|katydid|mantis/],
    ["butterfly", /butterfl|moth\b|skipper|monarch|admiral|hairstreak|sulphur|swallowtail|painted lady|fritillary|checkerspot|buckeye/]
]
// The first so many are birds.
var BIRDS = 13
var CLASSES = { Aves: "sparrow", Mammalia: "paw", Amphibia: "frog", Reptilia: "lizard", Insecta: "beetle" }
function animal(name, group) {
    var plain = String(name).toLowerCase()
    for (var i = 0; i < KINDS.length; i++)
        if (KINDS[i][1].test(plain) && (group === "Aves") === (i < BIRDS)) return KINDS[i][0]
    return CLASSES[group] || "paw"
}
