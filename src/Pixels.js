.pragma library

// The pictures on the sheet pixels.png, eight to a row; tools/pixels.py draws it.
var SIZE = 64
var NAMES = [
    "almanac", "animals", "bat", "bee", "beetle", "blueBird", "butterfly", "charts", "coyote", "cricket", "crow", "deer", "dictionary", "duck", "fishing",
    "fox", "frog", "garden", "goose", "grayBird", "greenBird", "hawk", "hedgehog", "horoscope", "hunting", "journal", "lizard", "look", "map", "moon", "otter",
    "owl", "paw", "rabbit", "raccoon", "redBird", "sky", "snake", "sparrow", "squirrel", "swan", "tarot", "turtle", "weather_cloud", "weather_fog",
    "weather_night", "weather_nightpartly", "weather_partly", "weather_rain", "weather_snow", "weather_storm", "weather_sun", "whiteBird", "yellowBird"
]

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
    ["otter", /\botter\b/], ["raccoon", /raccoon/],
    ["snake", /snake|racer|viper|adder|python|\bboa\b|cobra/], ["turtle", /turtle|tortoise|slider|terrapin|cooter/],
    ["bee", /\bbees?\b|bumble|wasp|hornet|yellowjacket|hoverfl/],
    ["cricket", /cricket|grasshopper|katydid|mantis/],
    ["butterfly", /butterfl|moth\b|skipper|monarch|admiral|hairstreak|sulphur|swallowtail|painted lady|fritillary|checkerspot|buckeye/]
]
// The first so many are birds.
var BIRDS = 13
var CLASSES = { Aves: "sparrow", Mammalia: "paw", Amphibia: "frog", Reptilia: "lizard", Insecta: "beetle" }
// The same for a name somebody typed, whose class isn't known.
function guess(name, group) {
    if (group) return animal(name, group)
    var bird = animal(name, "Aves")
    return bird !== CLASSES.Aves || /\bbird|wren|sparrow|finch|thrush|quail|pheasant|turkey|woodpecker|lark/i.test(name) ? bird : animal(name, "")
}
function animal(name, group) {
    var plain = String(name).toLowerCase()
    for (var i = 0; i < KINDS.length; i++)
        if (KINDS[i][1].test(plain) && (group === "Aves") === (i < BIRDS)) return KINDS[i][0]
    return CLASSES[group] || "paw"
}
