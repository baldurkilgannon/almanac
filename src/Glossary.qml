import QtQuick

// The dictionary: what the words in this window mean, and where to read more.
// wiki is the title of an article in the English Wikipedia.
QtObject {
    id: root

    readonly property var groups: [
        { key: "wheel", label: qsTr("Wheel of the year") }, { key: "feast", label: qsTr("Feast days") },
        { key: "phase", label: qsTr("The Moon") }, { key: "moon", label: qsTr("Named full moons") },
        { key: "sign", label: qsTr("Zodiac signs") }, { key: "planet", label: qsTr("Planets and points") },
        { key: "house", label: qsTr("Houses") }, { key: "aspect", label: qsTr("Aspects") },
        { key: "chart", label: qsTr("Reading a chart") }, { key: "tarot", label: qsTr("Tarot words") },
        { key: "garden", label: qsTr("In the garden") }, { key: "card", label: qsTr("Tarot cards") }
    ]

    readonly property var entries: [
        { group: "wheel", key: "wheel", name: qsTr("Wheel of the year"), wiki: "Wheel of the Year", text: qsTr("Eight festivals spread evenly round the year: the two solstices, the two equinoxes, and the four days between them. The set of eight was put together by British pagans in the 1950s from older customs, many of them Celtic and Germanic. South of the equator it is turned by half a year.") },
        { group: "wheel", key: "yule", name: qsTr("Yule"), wiki: "Yule", text: qsTr("The winter solstice, the longest night. Yule was a midwinter feast of the Germanic peoples, later folded into Christmas, which kept its log, its ham and its evergreens. From here the days get longer.") },
        { group: "wheel", key: "imbolc", name: qsTr("Imbolc"), wiki: "Imbolc", text: qsTr("Halfway from the winter solstice to the spring equinox. A Gaelic festival tied to lambing and to Brigid, goddess and later saint. Homes were cleaned, Brigid's crosses were woven from rushes, and people looked for signs of how long winter would last.") },
        { group: "wheel", key: "ostara", name: qsTr("Ostara"), wiki: "Ēostre", text: qsTr("The spring equinox, when day and night are about equal and the light is gaining. The modern festival is named after Eostre, a goddess the monk Bede mentions once, in the 8th century. Her name is also where English gets Easter.") },
        { group: "wheel", key: "beltane", name: qsTr("Beltane"), wiki: "Beltane", text: qsTr("The Gaelic May Day and the start of summer. Cattle were driven out to pasture between two bonfires to protect them, and doors were dressed with yellow May flowers. Edinburgh still holds a large fire festival on the night before.") },
        { group: "wheel", key: "litha", name: qsTr("Litha"), wiki: "Summer solstice", text: qsTr("The summer solstice, the longest day. Midsummer bonfires are an old custom over much of Europe. The name Litha comes from Bede's list of Anglo-Saxon months, where it covered June and July.") },
        { group: "wheel", key: "lughnasadh", name: qsTr("Lughnasadh"), wiki: "Lughnasadh", text: qsTr("The Gaelic festival that opened the harvest, named after the god Lugh. There were fairs, athletic games, matchmaking and climbs up hills. The English Lammas, or loaf mass, falls on the same day, when bread from the new wheat was blessed.") },
        { group: "wheel", key: "mabon", name: qsTr("Mabon"), wiki: "September equinox", text: qsTr("The autumn equinox and the second harvest. The name is recent: the American writer Aidan Kelly gave it in the 1970s, after a figure in Welsh legend. Harvest homes and thanksgivings around this time are far older.") },
        { group: "wheel", key: "samhain", name: qsTr("Samhain"), wiki: "Samhain", text: qsTr("The Gaelic end of harvest and beginning of the dark half of the year, said roughly \"SAH-win\". Herds came down from summer pasture, bonfires were lit, and the border with the otherworld was thought to be thin. Many Halloween customs come from it.") },
        { group: "wheel", key: "solstice", name: qsTr("Solstice"), wiki: "Solstice", text: qsTr("The two moments in the year when the Sun is farthest north or south in the sky. They bring the longest and shortest days. The word is Latin for the Sun standing still, because its noon height hardly changes for several days.") },
        { group: "wheel", key: "equinox", name: qsTr("Equinox"), wiki: "Equinox", text: qsTr("The two moments in the year when the Sun crosses the equator. Day and night are nearly the same length all over the world, and the Sun rises due east and sets due west.") },

        { group: "feast", key: "twelfthNight", name: qsTr("Twelfth Night"), wiki: "Twelfth Night (holiday)", text: qsTr("The last evening of Christmas, on the eve of Epiphany. It used to be the biggest party of the season, with a cake that had a bean baked in it: whoever found the bean was king for the night. Decorations traditionally come down by now.") },
        { group: "feast", key: "candlemas", name: qsTr("Candlemas"), wiki: "Candlemas", text: qsTr("Forty days after Christmas, when churches bless the year's candles. An old saying holds that a bright Candlemas means more winter to come. German settlers took the same idea to Pennsylvania, where it became Groundhog Day.") },
        { group: "feast", key: "walpurgis", name: qsTr("Walpurgis Night"), wiki: "Walpurgis Night", text: qsTr("The eve of May Day, named after Saint Walpurga. German folklore has witches meeting on the Brocken mountain, and bonfires are lit to keep them off. In Sweden it is the night to sing spring in.") },
        { group: "feast", key: "midsummer", name: qsTr("Midsummer, St John's Day"), wiki: "Saint John's Eve", text: qsTr("The feast of John the Baptist, kept with bonfires the evening before. Herbs picked on this night were thought to be at their strongest, St John's wort above all.") },
        { group: "feast", key: "michaelmas", name: qsTr("Michaelmas"), wiki: "Michaelmas", text: qsTr("The feast of the archangel Michael. In England it was one of the four days that divided the business year: rents fell due, farm workers were hired, and a goose was eaten. Blackberries were not to be picked after it.") },
        { group: "feast", key: "allHallows", name: qsTr("All Hallows"), wiki: "All Saints' Day", text: qsTr("All Saints' Day, for every saint, known and unknown. The evening before is All Hallows' Eve, which was shortened to Halloween.") },
        { group: "feast", key: "allSouls", name: qsTr("All Souls"), wiki: "All Souls' Day", text: qsTr("A day to remember the dead. Families visit and light candles on graves. In medieval England children and the poor went from door to door for soul cakes, one of the roots of trick or treating. Mexico's Day of the Dead ends on the same day.") },
        { group: "feast", key: "martinmas", name: qsTr("Martinmas"), wiki: "Saint Martin's Day", text: qsTr("The feast of Martin of Tours, who cut his cloak in two to share it with a beggar. It marked the end of the farming year, when the new wine was tasted. Children carry lanterns, and in much of Europe there is goose for dinner.") },
        { group: "feast", key: "stLucy", name: qsTr("St Lucy's Day"), wiki: "Saint Lucy's Day", text: qsTr("A feast of light in the dark of December. In Scandinavia a girl in white wears a crown of candles and leads a singing procession. Under the old Julian calendar it fell near the winter solstice.") },

        { group: "phase", key: "new", name: qsTr("New Moon"), wiki: "New moon", text: qsTr("The Moon is between the Earth and the Sun, so its lit side faces away and it cannot be seen. By custom a time to begin things. Solar eclipses can only happen now.") },
        { group: "phase", key: "waxingCrescent", name: qsTr("Waxing crescent"), wiki: "Lunar phase", text: qsTr("A thin, growing sliver low in the west after sunset. Often the dark part glows faintly too: that is earthshine, sunlight reflected off the Earth.") },
        { group: "phase", key: "firstQuarter", name: qsTr("First quarter"), wiki: "Lunar phase", text: qsTr("Half lit and growing, a quarter of the way through the month. It is highest around sunset and sets around midnight. The best time to look at craters, along the line between light and dark.") },
        { group: "phase", key: "waxingGibbous", name: qsTr("Waxing gibbous"), wiki: "Lunar phase", text: qsTr("More than half lit and still growing. It is up in the afternoon and stays up most of the night. Gibbous comes from the Latin for a hump.") },
        { group: "phase", key: "full", name: qsTr("Full Moon"), wiki: "Full moon", text: qsTr("The Earth is between the Sun and the Moon, so the whole face is lit. It rises at about sunset and sets at about sunrise. By custom a time when things come to a head. Lunar eclipses can only happen now.") },
        { group: "phase", key: "waningGibbous", name: qsTr("Waning gibbous"), wiki: "Lunar phase", text: qsTr("More than half lit and shrinking. It rises later each evening and is still up in the west after sunrise. By custom a time to share and to give thanks.") },
        { group: "phase", key: "lastQuarter", name: qsTr("Last quarter"), wiki: "Lunar phase", text: qsTr("Half lit and shrinking. It rises around midnight and is highest around sunrise. By custom a time to finish, clear out and let go.") },
        { group: "phase", key: "waningCrescent", name: qsTr("Waning crescent"), wiki: "Lunar phase", text: qsTr("The last thin sliver, seen in the east before dawn. By custom a time to rest before the next new moon.") },
        { group: "phase", key: "lunarMonth", name: qsTr("Lunar month"), wiki: "Lunar month", text: qsTr("The time from one new moon to the next, about 29 and a half days. Twelve of them come to 354 days, which is why moon phases slip about eleven days earlier each year.") },
        { group: "phase", key: "eclipse", name: qsTr("Eclipse"), wiki: "Eclipse", text: qsTr("At a solar eclipse the Moon covers the Sun; at a lunar one the Earth's shadow falls on the Moon. The Moon's path is tilted, so most new and full moons miss. Never look at the Sun without proper eclipse glasses.") },

        { group: "moon", key: "wolf", name: qsTr("Wolf Moon"), wiki: "Full moon", text: qsTr("January's full moon, named for the wolves heard howling in midwinter. Like most names here it was spread by American farmers' almanacs, which drew on Native American and colonial names.") },
        { group: "moon", key: "snow", name: qsTr("Snow Moon"), wiki: "Full moon", text: qsTr("February's full moon, after the heavy snow of the month in North America. Also called the Hunger Moon, because food ran short.") },
        { group: "moon", key: "worm", name: qsTr("Worm Moon"), wiki: "Full moon", text: qsTr("March's full moon, when the ground thaws and worm casts show again. Other names are Sap Moon, for the maple sugar season, and Lenten Moon.") },
        { group: "moon", key: "pink", name: qsTr("Pink Moon"), wiki: "Full moon", text: qsTr("April's full moon. The Moon itself is not pink: the name is for wild ground phlox, one of the first flowers of spring in eastern North America.") },
        { group: "moon", key: "flower", name: qsTr("Flower Moon"), wiki: "Full moon", text: qsTr("May's full moon, when flowers are everywhere. Also called the Milk Moon or the Corn Planting Moon.") },
        { group: "moon", key: "strawberry", name: qsTr("Strawberry Moon"), wiki: "Full moon", text: qsTr("June's full moon, named for the short strawberry season. In Europe it was the Rose Moon or the Mead Moon.") },
        { group: "moon", key: "buck", name: qsTr("Buck Moon"), wiki: "Full moon", text: qsTr("July's full moon, when bucks grow their new antlers. Also called the Thunder Moon, for summer storms, and the Hay Moon.") },
        { group: "moon", key: "sturgeon", name: qsTr("Sturgeon Moon"), wiki: "Full moon", text: qsTr("August's full moon, when the big sturgeon of the Great Lakes were easiest to catch.") },
        { group: "moon", key: "corn", name: qsTr("Corn Moon"), wiki: "Full moon", text: qsTr("September's full moon when it is not the Harvest Moon, named for the corn being brought in.") },
        { group: "moon", key: "harvest", name: qsTr("Harvest Moon"), wiki: "Harvest moon", text: qsTr("The full moon nearest the September equinox. For several evenings running it rises soon after sunset, which gave farmers extra light to bring the crops in.") },
        { group: "moon", key: "hunter", name: qsTr("Hunter's Moon"), wiki: "Hunter's moon", text: qsTr("The full moon after the Harvest Moon, usually in October. The fields are bare and the game is fat, so it was the time to hunt and lay in meat for winter.") },
        { group: "moon", key: "beaver", name: qsTr("Beaver Moon"), wiki: "Full moon", text: qsTr("November's full moon, when beavers finish their lodges for winter and trappers set their last traps before the ice. Also called the Frost Moon.") },
        { group: "moon", key: "cold", name: qsTr("Cold Moon"), wiki: "Full moon", text: qsTr("December's full moon, as winter sets in. Also the Long Night Moon: near the solstice it rides high and stays up longer than any other.") },
        { group: "moon", key: "blue", name: qsTr("Blue Moon"), wiki: "Blue moon", text: qsTr("The second full moon in one calendar month, which happens every two or three years. It is not blue. This meaning began as a magazine's mistake in 1946; the older one is the third full moon in a season that has four.") },

        { group: "sign", key: "sign.aries", name: qsTr("Aries"), wiki: "Aries (astrology)", text: qsTr("The Ram, about 21 March to 19 April. Cardinal fire, ruled by Mars. Quick, direct and brave, better at starting than at waiting.") },
        { group: "sign", key: "sign.taurus", name: qsTr("Taurus"), wiki: "Taurus (astrology)", text: qsTr("The Bull, about 20 April to 20 May. Fixed earth, ruled by Venus. Steady, patient and fond of comfort, and hard to move once settled.") },
        { group: "sign", key: "sign.gemini", name: qsTr("Gemini"), wiki: "Gemini (astrology)", text: qsTr("The Twins, about 21 May to 20 June. Mutable air, ruled by Mercury. Curious, talkative and quick, with two minds about most things.") },
        { group: "sign", key: "sign.cancer", name: qsTr("Cancer"), wiki: "Cancer (astrology)", text: qsTr("The Crab, about 21 June to 22 July. Cardinal water, ruled by the Moon. Caring, protective and moody, with a soft inside and a shell.") },
        { group: "sign", key: "sign.leo", name: qsTr("Leo"), wiki: "Leo (astrology)", text: qsTr("The Lion, about 23 July to 22 August. Fixed fire, ruled by the Sun. Warm, proud and generous, and happiest with someone watching.") },
        { group: "sign", key: "sign.virgo", name: qsTr("Virgo"), wiki: "Virgo (astrology)", text: qsTr("The Maiden, about 23 August to 22 September. Mutable earth, ruled by Mercury. Careful, practical and helpful, with an eye for what is wrong.") },
        { group: "sign", key: "sign.libra", name: qsTr("Libra"), wiki: "Libra (astrology)", text: qsTr("The Scales, about 23 September to 22 October. Cardinal air, ruled by Venus. Fair, charming and sociable, and slow to decide.") },
        { group: "sign", key: "sign.scorpio", name: qsTr("Scorpio"), wiki: "Scorpio (astrology)", text: qsTr("The Scorpion, about 23 October to 21 November. Fixed water, ruled by Mars and, in modern astrology, Pluto. Intense, private and loyal, with a long memory.") },
        { group: "sign", key: "sign.sagittarius", name: qsTr("Sagittarius"), wiki: "Sagittarius (astrology)", text: qsTr("The Archer, about 22 November to 21 December. Mutable fire, ruled by Jupiter. Open, restless and frank, always after the bigger picture.") },
        { group: "sign", key: "sign.capricorn", name: qsTr("Capricorn"), wiki: "Capricorn (astrology)", text: qsTr("The Sea-goat, about 22 December to 19 January. Cardinal earth, ruled by Saturn. Disciplined, dry and ambitious, and in it for the long climb.") },
        { group: "sign", key: "sign.aquarius", name: qsTr("Aquarius"), wiki: "Aquarius (astrology)", text: qsTr("The Water-bearer, about 20 January to 18 February. Fixed air, in spite of the name, ruled by Saturn and, in modern astrology, Uranus. Independent, inventive and a little detached.") },
        { group: "sign", key: "sign.pisces", name: qsTr("Pisces"), wiki: "Pisces (astrology)", text: qsTr("The Fishes, about 19 February to 20 March. Mutable water, ruled by Jupiter and, in modern astrology, Neptune. Gentle, dreamy and absorbent, with loose edges.") },

        { group: "planet", key: "planet.sun", name: qsTr("Sun"), wiki: "Planets in astrology", text: qsTr("Who you are at the center: identity, will and vitality. It takes a year to go round the zodiac, a month in each sign. Your star sign is the one it was in when you were born.") },
        { group: "planet", key: "planet.moon", name: qsTr("Moon"), wiki: "Planets in astrology", text: qsTr("Feelings, habits and what makes you feel safe. The fastest of all: it changes sign about every two and a half days.") },
        { group: "planet", key: "planet.mercury", name: qsTr("Mercury"), wiki: "Planets in astrology", text: qsTr("Thinking, talking and short trips. Never far from the Sun, so it is always in the same sign as the Sun or the one next to it.") },
        { group: "planet", key: "planet.venus", name: qsTr("Venus"), wiki: "Planets in astrology", text: qsTr("Love, taste and money: what you like and how you are liked. In the sky it is the bright morning or evening star.") },
        { group: "planet", key: "planet.mars", name: qsTr("Mars"), wiki: "Planets in astrology", text: qsTr("Drive, anger and desire: how you go after what you want. It takes about two years to go round the zodiac.") },
        { group: "planet", key: "planet.jupiter", name: qsTr("Jupiter"), wiki: "Planets in astrology", text: qsTr("Growth, luck and belief, and overdoing it. About a year in each sign, twelve to go round.") },
        { group: "planet", key: "planet.saturn", name: qsTr("Saturn"), wiki: "Planets in astrology", text: qsTr("Limits, duty and time: where you work hardest and learn slowest. It takes about 29 years to go round, so it comes back to its birth place around age 29. That is the Saturn return.") },
        { group: "planet", key: "planet.uranus", name: qsTr("Uranus"), wiki: "Planets in astrology", text: qsTr("Change, surprise and independence. Discovered in 1781. It spends about seven years in a sign, so it says as much about your generation as about you.") },
        { group: "planet", key: "planet.neptune", name: qsTr("Neptune"), wiki: "Planets in astrology", text: qsTr("Dreams, faith and fog. Discovered in 1846. About fourteen years in a sign.") },
        { group: "planet", key: "planet.pluto", name: qsTr("Pluto"), wiki: "Planets in astrology", text: qsTr("Power, endings and starting over. Discovered in 1930, and still used by astrologers although astronomers now call it a dwarf planet. It takes 248 years to go round.") },
        { group: "planet", key: "ascendant", name: qsTr("Ascendant"), wiki: "Ascendant", text: qsTr("The point of the zodiac rising in the east at the moment of birth, also called the rising sign. It is how you come across. It moves through all twelve signs in a day, so it needs an exact birth time.") },
        { group: "planet", key: "midheaven", name: qsTr("Midheaven"), wiki: "Midheaven", text: qsTr("The highest point of the zodiac at the moment of birth. It stands for career and reputation: what you are known for.") },

        { group: "house", key: "house", name: qsTr("House"), wiki: "House (astrology)", text: qsTr("A birth chart is cut into twelve houses, each an area of life, counted from the ascendant. Signs say how, planets say what, and houses say where. They need an exact birth time.") },
        { group: "house", key: "house.1", name: qsTr("1st house"), wiki: "House (astrology)", text: qsTr("You: body, looks and first impressions.") },
        { group: "house", key: "house.2", name: qsTr("2nd house"), wiki: "House (astrology)", text: qsTr("Money, belongings and what you value.") },
        { group: "house", key: "house.3", name: qsTr("3rd house"), wiki: "House (astrology)", text: qsTr("Talking, learning, brothers and sisters, neighbors and short trips.") },
        { group: "house", key: "house.4", name: qsTr("4th house"), wiki: "House (astrology)", text: qsTr("Home, family and roots.") },
        { group: "house", key: "house.5", name: qsTr("5th house"), wiki: "House (astrology)", text: qsTr("Fun, romance, children and making things.") },
        { group: "house", key: "house.6", name: qsTr("6th house"), wiki: "House (astrology)", text: qsTr("Daily work, health and routines, and pets.") },
        { group: "house", key: "house.7", name: qsTr("7th house"), wiki: "House (astrology)", text: qsTr("Partners of every kind, in love, in business and in quarrels.") },
        { group: "house", key: "house.8", name: qsTr("8th house"), wiki: "House (astrology)", text: qsTr("What is shared or hidden: joint money, sex, death and inheritance.") },
        { group: "house", key: "house.9", name: qsTr("9th house"), wiki: "House (astrology)", text: qsTr("Long journeys, higher study and belief.") },
        { group: "house", key: "house.10", name: qsTr("10th house"), wiki: "House (astrology)", text: qsTr("Career, reputation and public life.") },
        { group: "house", key: "house.11", name: qsTr("11th house"), wiki: "House (astrology)", text: qsTr("Friends, groups and hopes.") },
        { group: "house", key: "house.12", name: qsTr("12th house"), wiki: "House (astrology)", text: qsTr("Solitude, dreams, secrets and what goes on behind the scenes.") },

        { group: "aspect", key: "aspect", name: qsTr("Aspect"), wiki: "Astrological aspect", text: qsTr("An angle between two planets, seen from the Earth. Some angles are said to help the two work together, others to set them against each other. They are the lines across the middle of a chart.") },
        { group: "aspect", key: "conjunction", name: qsTr("Conjunction"), wiki: "Conjunction (astronomy)", text: qsTr("Two planets in the same place, 0° apart. Their meanings blend, for better or worse. In the sky they really do stand close together.") },
        { group: "aspect", key: "sextile", name: qsTr("Sextile"), wiki: "Astrological aspect", text: qsTr("60° apart, a sixth of the circle. A mild, friendly aspect: a chance that still has to be taken.") },
        { group: "aspect", key: "square", name: qsTr("Square"), wiki: "Astrological aspect", text: qsTr("90° apart, a quarter of the circle. Friction. Uncomfortable, and often what gets things moving.") },
        { group: "aspect", key: "trine", name: qsTr("Trine"), wiki: "Astrological aspect", text: qsTr("120° apart, a third of the circle, usually in signs of the same element. Ease and talent, so natural that it can go unused.") },
        { group: "aspect", key: "opposition", name: qsTr("Opposition"), wiki: "Opposition (astronomy)", text: qsTr("180° apart, on opposite sides of the circle. A tug of war that asks for balance. A planet opposite the Sun is up all night and at its brightest.") },

        { group: "chart", key: "natalChart", name: qsTr("Birth chart"), wiki: "Natal astrology", text: qsTr("A map of the sky as seen from where and when you were born, also called a natal chart. The planets' places are astronomy and can be checked. What they are said to mean is tradition, not science.") },
        { group: "chart", key: "zodiac", name: qsTr("Zodiac"), wiki: "Zodiac", text: qsTr("The band of sky the Sun, Moon and planets move through, divided into twelve signs of 30°. The signs start at the spring equinox and no longer line up with the constellations they are named after, because the Earth slowly wobbles.") },
        { group: "chart", key: "element", name: qsTr("Element"), wiki: "Classical element", text: qsTr("Each sign and each tarot suit belongs to one of four. Fire acts, earth builds, air thinks and water feels.") },
        { group: "chart", key: "modality", name: qsTr("Cardinal, fixed and mutable"), wiki: "Astrological sign", text: qsTr("Three ways a sign can work, by where it falls in its season. Cardinal signs begin, fixed signs hold on and mutable signs adapt.") },
        { group: "chart", key: "transit", name: qsTr("Transit"), wiki: "Astrological transit", text: qsTr("Where a planet is now, compared with where things were at your birth. A daily horoscope made from your own chart is a reading of the day's transits.") },
        { group: "chart", key: "retrograde", name: qsTr("Retrograde"), wiki: "Apparent retrograde motion", text: qsTr("When a planet seems to go backwards for a while. It is an effect of viewing it from a moving Earth, like a slower car seeming to slip back as you pass it. Mercury does it three or four times a year, for about three weeks.") },
        { group: "chart", key: "decan", name: qsTr("Decan"), wiki: "Decan", text: qsTr("A third of a sign, 10° long, each with a planet of its own. There are 36 of them, which matches the tarot's number cards from two to ten.") },

        { group: "tarot", key: "tarot", name: qsTr("Tarot"), wiki: "Tarot", text: qsTr("A pack of 78 cards. It began as a card game in northern Italy in the 1400s, and games with it are still played. Its use for fortune telling is first well recorded in 18th century France.") },
        { group: "tarot", key: "majorArcana", name: qsTr("Major arcana"), wiki: "Major Arcana", text: qsTr("The 22 picture cards from the Fool to the World. Arcana is Latin for secrets. They are read as the large themes of a life, and in the card game they were the trumps.") },
        { group: "tarot", key: "minorArcana", name: qsTr("Minor arcana"), wiki: "Minor Arcana", text: qsTr("The other 56 cards: four suits, each with an ace to ten and four court cards. They are read as everyday matters.") },
        { group: "tarot", key: "wands", name: qsTr("Wands"), wiki: "Suit of wands", text: qsTr("The suit of fire: work, ideas, ambition and energy. Clubs in ordinary playing cards.") },
        { group: "tarot", key: "cups", name: qsTr("Cups"), wiki: "Suit of cups", text: qsTr("The suit of water: love, feelings, friendship and dreams. Hearts in ordinary playing cards.") },
        { group: "tarot", key: "swords", name: qsTr("Swords"), wiki: "Suit of swords", text: qsTr("The suit of air: thought, truth, words and conflict. Spades in ordinary playing cards.") },
        { group: "tarot", key: "pentacles", name: qsTr("Pentacles"), wiki: "Suit of coins", text: qsTr("The suit of earth: money, home, health and craft. Older decks call it coins. Diamonds in ordinary playing cards.") },
        { group: "tarot", key: "court", name: qsTr("Court cards"), wiki: "Face card", text: qsTr("The page, knight, queen and king of each suit. They can stand for a person, or for a way of going about things.") },
        { group: "tarot", key: "reversed", name: qsTr("Reversed card"), wiki: "Tarot card reading", text: qsTr("A card that comes up upside down. Many readers take it as the card's meaning blocked, turned inward or overdone. Others turn every card upright. You can switch it off on the Tarot page.") },
        { group: "tarot", key: "rws", name: qsTr("Rider-Waite-Smith"), wiki: "Rider–Waite Tarot", text: qsTr("The best known tarot deck, published in London in 1909. Pamela Colman Smith drew it and Arthur Edward Waite directed it. It gave every number card a scene of its own, and most decks since then follow it.") },
        { group: "tarot", key: "goldenDawn", name: qsTr("Golden Dawn"), wiki: "Hermetic Order of the Golden Dawn", text: qsTr("A society of magicians in London in the 1880s and 1890s. It matched every tarot card with a planet, a sign or an element. Those are the matches shown on the Tarot page. Waite and Smith were both members.") },

        { group: "garden", key: "frostDate", name: qsTr("Frost dates"), wiki: "Growing season", text: qsTr("The average last frost of spring and first frost of autumn. The time between them is the growing season. They are averages: about half of all years have a later last frost, so watch the forecast before planting anything tender.") },
        { group: "garden", key: "zone", name: qsTr("Growing zone"), wiki: "Hardiness zone", text: qsTr("A number for how cold an average winter gets, from 1, the coldest, to 13. It tells you which plants live through the winter where you are. It says nothing about summer heat, rain or when to sow.") },
        { group: "garden", key: "startIndoors", name: qsTr("Start indoors"), wiki: "Seedling", text: qsTr("Sow in small pots on a bright windowsill or under a lamp, weeks before it is warm enough outside. Good for slow, tender plants such as tomatoes and peppers.") },
        { group: "garden", key: "sowOutside", name: qsTr("Sow outside"), wiki: "Sowing", text: qsTr("Put the seed straight into the ground where the plant will grow. Best for roots, such as carrots, and for beans and peas, which dislike being moved.") },
        { group: "garden", key: "plantOut", name: qsTr("Plant out"), wiki: "Transplanting", text: qsTr("Move young plants, bulbs or tubers into the garden. Get seedlings used to the outdoors first, a few hours longer each day for a week or so. Gardeners call that hardening off.") },
        { group: "garden", key: "moonPlanting", name: qsTr("Planting by the Moon"), wiki: "Agricultural astrology", text: qsTr("The old custom of sowing leafy and fruiting crops while the Moon grows and roots while it shrinks. Studies have not found that it makes a real difference, but it is a pleasant way to keep a rhythm.") }
    ]

    readonly property var byKey: {
        const all = {}
        entries.forEach(e => all[e.key] = e)
        return all
    }

    function entry(key) { return byKey[key] }
    function groupName(key) { return groups.find(g => g.key === key).label }
    function link(title) { return "https://en.wikipedia.org/wiki/" + encodeURIComponent(title.replace(/ /g, "_")) }
}
