import QtQml

// Plants by name, beside the crops of the dictionary, and their Wikipedia articles.
QtObject {
    readonly property var names: ({
        apple: qsTr("Apple"), pear: qsTr("Pear"), peach: qsTr("Peach"), raspberry: qsTr("Raspberries"), strawberry: qsTr("Strawberries"), blueberry: qsTr("Blueberries"), grape: qsTr("Grapes"),
        fig: qsTr("Fig"), olive: qsTr("Olive"), citrus: qsTr("Citrus"), avocado: qsTr("Avocado"), banana: qsTr("Banana"), mango: qsTr("Mango"), rhubarb: qsTr("Rhubarb"), asparagus: qsTr("Asparagus"),
        lavender: qsTr("Lavender"), rosemary: qsTr("Rosemary"), pomegranate: qsTr("Pomegranate"), pricklyPear: qsTr("Prickly pear"),
        coneflower: qsTr("Purple coneflower"), butterflyWeed: qsTr("Butterfly weed"), blackEyedSusan: qsTr("Black-eyed Susan"), newEnglandAster: qsTr("New England aster"), beeBalm: qsTr("Bee balm"),
        serviceberry: qsTr("Serviceberry"), fireweed: qsTr("Fireweed"), blanketFlower: qsTr("Blanket flower"), wildBergamot: qsTr("Wild bergamot"), redOsier: qsTr("Red osier dogwood"),
        littleBluestem: qsTr("Little bluestem"), prairieConeflower: qsTr("Prairie coneflower"), rockyPenstemon: qsTr("Rocky Mountain penstemon"), coralHoneysuckle: qsTr("Coral honeysuckle"),
        beautyberry: qsTr("Beautyberry"), muhlyGrass: qsTr("Muhly grass"), firebush: qsTr("Firebush"), coontie: qsTr("Coontie"), desertMarigold: qsTr("Desert marigold"), parryPenstemon: qsTr("Parry's penstemon"),
        brittlebush: qsTr("Brittlebush"), chuparosa: qsTr("Chuparosa"), agave: qsTr("Agave"), rabbitbrush: qsTr("Rabbitbrush"), californiaPoppy: qsTr("California poppy"), ceanothus: qsTr("California lilac"),
        clevelandSage: qsTr("Cleveland sage"), toyon: qsTr("Toyon"), manzanita: qsTr("Manzanita"), redCurrant: qsTr("Red-flowering currant"), oregonGrape: qsTr("Oregon grape"), salal: qsTr("Salal"),
        swordFern: qsTr("Sword fern"), camas: qsTr("Camas"), lingonberry: qsTr("Lingonberry"), wildRose: qsTr("Wild rose"), bellflower: qsTr("Harebell"), arcticPoppy: qsTr("Arctic poppy"),
        foxglove: qsTr("Foxglove"), oxeyeDaisy: qsTr("Oxeye daisy"), fieldScabious: qsTr("Field scabious"), primrose: qsTr("Primrose"), hawthorn: qsTr("Hawthorn"), hazel: qsTr("Hazel"),
        thyme: qsTr("Thyme"), rockrose: qsTr("Rockrose"), strawberryTree: qsTr("Strawberry tree"), kangarooPaw: qsTr("Kangaroo paw"), bottlebrush: qsTr("Bottlebrush"), grevillea: qsTr("Grevillea"),
        lillyPilly: qsTr("Lilly pilly"), paperDaisy: qsTr("Paper daisy"), harakeke: qsTr("New Zealand flax"), hebe: qsTr("Hebe"), kowhai: qsTr("Kōwhai"), tiKouka: qsTr("Cabbage tree"),
        kokio: qsTr("Hawaiian hibiscus"), naupaka: qsTr("Naupaka"), aalii: qsTr("ʻAʻaliʻi"), hydrangea: qsTr("Hydrangea"), camellia: qsTr("Camellia"), japaneseMaple: qsTr("Japanese maple"), toadLily: qsTr("Toad lily"),
        azalea: qsTr("Azalea"), peony: qsTr("Peony"), siberianIris: qsTr("Siberian iris"), daylily: qsTr("Daylily"), agapanthus: qsTr("Agapanthus"), redHotPoker: qsTr("Red hot poker"), aloe: qsTr("Aloe"),
        leonotis: qsTr("Wild dagga"), ixora: qsTr("Ixora"), hibiscus: qsTr("Hibiscus"), jasmine: qsTr("Jasmine"), torchGinger: qsTr("Torch ginger"), heliconia: qsTr("Heliconia"), lantana: qsTr("Lantana"),
        passionFlower: qsTr("Passion flower"), ceibo: qsTr("Ceibo"), salvia: qsTr("Salvia"),
        fuchsia: qsTr("Fuchsia"), escallonia: qsTr("Escallonia"), gunnera: qsTr("Gunnera"), desertRose: qsTr("Desert rose"), caper: qsTr("Caper"), tulip: qsTr("Tulip"),
        rose: qsTr("Rose"), mint: qsTr("Mint"), sage: qsTr("Sage"), fern: qsTr("Fern"), succulent: qsTr("Succulent"), cactus: qsTr("Cactus"), pothos: qsTr("Pothos"), peaceLily: qsTr("Peace lily"),
        snakePlant: qsTr("Snake plant"), monstera: qsTr("Monstera"), spiderPlant: qsTr("Spider plant")
    })
    readonly property var articles: ({
        fuchsia: "Fuchsia magellanica", escallonia: "Escallonia rubra", gunnera: "Gunnera tinctoria", desertRose: "Adenium obesum",
        grape: "Vitis vinifera", fig: "Common fig", citrus: "Citrus", pricklyPear: "Opuntia", coneflower: "Echinacea purpurea", butterflyWeed: "Asclepias tuberosa", blackEyedSusan: "Rudbeckia hirta",
        newEnglandAster: "Symphyotrichum novae-angliae", beeBalm: "Monarda didyma", serviceberry: "Amelanchier", fireweed: "Chamaenerion angustifolium", blanketFlower: "Gaillardia aristata", wildBergamot: "Monarda fistulosa",
        redOsier: "Cornus sericea", littleBluestem: "Schizachyrium scoparium", prairieConeflower: "Ratibida columnifera", rockyPenstemon: "Penstemon strictus", coralHoneysuckle: "Lonicera sempervirens",
        beautyberry: "Callicarpa americana", muhlyGrass: "Muhlenbergia capillaris", firebush: "Hamelia patens", coontie: "Zamia integrifolia", desertMarigold: "Baileya multiradiata", parryPenstemon: "Penstemon parryi",
        brittlebush: "Encelia farinosa", chuparosa: "Justicia californica", rabbitbrush: "Ericameria nauseosa", californiaPoppy: "Eschscholzia californica", ceanothus: "Ceanothus", clevelandSage: "Salvia clevelandii",
        toyon: "Heteromeles", redCurrant: "Ribes sanguineum", oregonGrape: "Berberis aquifolium", salal: "Gaultheria shallon", swordFern: "Polystichum munitum", camas: "Camassia quamash", lingonberry: "Vaccinium vitis-idaea",
        wildRose: "Rose", bellflower: "Campanula rotundifolia", arcticPoppy: "Papaver radicatum", foxglove: "Digitalis purpurea", oxeyeDaisy: "Leucanthemum vulgare", fieldScabious: "Knautia arvensis",
        primrose: "Primula vulgaris", hawthorn: "Crataegus monogyna", hazel: "Corylus avellana", rockrose: "Cistus", strawberryTree: "Arbutus unedo", kangarooPaw: "Kangaroo paw", bottlebrush: "Callistemon",
        lillyPilly: "Syzygium smithii", paperDaisy: "Xerochrysum bracteatum", harakeke: "Phormium tenax", hebe: "Hebe (plant)", kowhai: "Kōwhai", tiKouka: "Cordyline australis", kokio: "Hibiscus arnottianus",
        naupaka: "Scaevola taccada", aalii: "Dodonaea viscosa", japaneseMaple: "Acer palmatum", toadLily: "Tricyrtis hirta", siberianIris: "Iris sibirica", redHotPoker: "Kniphofia", leonotis: "Leonotis leonurus",
        torchGinger: "Etlingera elatior", passionFlower: "Passiflora", ceibo: "Erythrina crista-galli", mint: "Mentha", sage: "Salvia officinalis", succulent: "Succulent plant", pothos: "Epipremnum aureum",
        peaceLily: "Spathiphyllum", snakePlant: "Dracaena trifasciata", monstera: "Monstera deliciosa", spiderPlant: "Chlorophytum comosum"
    })
    function name(key) { return glossary.crops[key] || names[key] || "" }
    // The key of a plant somebody typed, whatever the capitals.
    function find(text) {
        const said = String(text).trim().toLowerCase()
        return Object.keys(glossary.crops).concat(Object.keys(names)).find(key => name(key).toLowerCase() === said) || ""
    }
    readonly property var all: Object.keys(glossary.crops).concat(Object.keys(names)).map(name)
}
