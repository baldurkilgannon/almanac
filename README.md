# Almanac

Today at a glance, and one window for the tarot, horoscope and moon plugins on
the Omarchy bar.

![Today](docs/today.png)

- **Today:** the Moon, the wheel of the year with its eight turning points, and
  the feasts and named moons coming up. Solstices and equinoxes are worked out on
  your computer, to within a couple of minutes. South of the equator the wheel turns the other way
  round; the hemisphere is set on the Moon page.
- **Garden:** pick a town to get the week's weather, its usual frost dates and rough
  growing zone, what to sow and plant now, and the old rules for planting by the Moon.
- **Animals:** the birds and animals people see most around your town this month, which of
  them are best seen now, and what twenty familiar ones were said to foretell.
- **Tarot:** look through decks and pick one. Click a card for its upright and reversed
  meanings, the story behind it, and the planet, sign or element that goes with it.
- **Charts:** birth charts for you, your friends and family, and famous people, each with
  its wheel, planets, houses and what they mean. Compare any two for compatibility: how
  they rate for spark, warmth, talk and staying power against random couples, and the links
  behind it. Charts with a birth time are exact to a few hundredths of a degree.
- **Horoscope and Moon:** change how they look. Changes show on the bar straight away.
- **Night sky:** the sky over your town, any time of any night: constellations, planets and
  the Moon, when each planet is up, and the meteor showers and eclipses coming. Click
  anything to see what it is, and drag the chart round to face another way. Times are in
  your computer's time zone.
- **Dictionary:** what the holidays, moons, stars, animals, signs, planets, houses, cards and garden words
  mean, by subject or A to Z, each with a link to Wikipedia. Clicking a holiday or a moon
  on the Today page explains it on the spot.
- **Look:** the window follows the desktop's theme, or takes another installed Omarchy
  theme, colors of your own from a color wheel, and one of four fonts each for titles and
  text. The desktop itself is never changed. Kept in `~/.config/almanac/look.json`.

![Garden](docs/garden.png)

![Animals](docs/animals.png)

![Night sky](docs/sky.png)

![Tarot](docs/tarot.png)

![Compatibility](docs/charts.png)

![Look](docs/look.png)

It needs the plugins it sets: omarchy-tarot, omarchy-horoscope and omarchy-moon.
Any of them can be missing; its page says so.

## Shortcuts

| Key | What it does |
|---|---|
| 1 – 9, 0 | Go to a page, in the order of the list |
| B | Sidebar with or without names |
| / | Look something up in the dictionary |
| I | More about the holiday |
| ↑ ↓ | Another deck, chart, word or night |
| C | One chart, or two compared |
| U | Use the deck |
| L | See the cards one by one, or go back |
| ← → | Go round the year, through the cards or the night |
| ? | Show or hide the shortcuts |
| Q | Quit |

## What is sent where

Nothing, until you search for a town. Then what you typed, and the position of the
town you pick (rounded to about a kilometre), go to [Open-Meteo](https://open-meteo.com).
The forecast is asked for again when you open or return to the window, at most once an
hour. The town is kept in `~/.config/almanac/place.json`; "Forget my town" deletes it.
Open-Meteo's free service is for non-commercial use.

The Animals page asks nothing until you press "Look around". Then the town's position,
rounded to about ten kilometres, goes to [iNaturalist](https://www.inaturalist.org) once a
month, and the number of an animal when you click it. "Turn off" stops it and deletes the list.
The night sky is worked out on your computer.

Birth details never leave your computer. Yours are the horoscope plugin's own
(`~/.local/state/baldur.horoscope/birth.json`), so the bar follows a change; everybody
else's are in `~/.local/share/almanac/people.json`, which only you can read. "Somebody
famous" sends the name you type to [Wikidata](https://www.wikidata.org) and gets back a birth date.

"Read more on Wikipedia" opens the article in your browser.

Frost dates come from the lowest temperature of each day in the last twenty years. The
growing zone uses the US hardiness scale, but is an estimate, not the official map.

## Decks

"Open decks folder" opens `~/.local/share/baldur.tarot/decks`. Put a deck's folder
there and it appears in the list. The README of omarchy-tarot says how to make one.

## Build

    bin/build
    bin/test
    cmake --install build --prefix ~/.local

Needs CMake and Qt 6. The tests also need `jq`. Settings are changed with
`omarchy bar set`; Almanac never edits Omarchy's files itself.

## Credits

- Titles: [Manaspace](https://zone38.net/font/) by codeman38, after the lettering in *Secret of Mana*.
- Text: [Departure Mono](https://departuremono.com) by Helena Zhang, SIL Open Font License.
- Also under the SIL Open Font License: [Literata](https://github.com/googlefonts/literata),
  [Atkinson Hyperlegible](https://www.brailleinstitute.org/freefont/) by the Braille Institute, and
  [IM Fell English](https://iginomarini.com/fell/) by Igino Marini.
- Planet positions: [Astronomy Engine](https://github.com/cosinekitty/astronomy) by Don Cross, MIT.
- Famous birth dates: [Wikidata](https://www.wikidata.org), CC0. Towns: GeoNames, CC BY 4.0, from omarchy-horoscope.
- Stars and constellation lines: [d3-celestial](https://github.com/ofrohn/d3-celestial) by Olaf Frohn, BSD
  (`src/SkyData-LICENSE.txt`).
- Animal sightings: [iNaturalist](https://www.inaturalist.org) and the people who share them. Its
  descriptions are from Wikipedia, CC BY-SA.
- Weather data by [Open-Meteo.com](https://open-meteo.com), CC BY 4.0.
- Astronomy after Jean Meeus, *Astronomical Algorithms*.

The fonts' licenses are beside them in `src/fonts`. The rest is MIT.
