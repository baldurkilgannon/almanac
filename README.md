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
- **Tarot:** look through decks and pick one.
- **Horoscope and Moon:** change how they look. Changes show on the bar straight away.

![Garden](docs/garden.png)

![Tarot](docs/tarot.png)

It needs the plugins it sets: omarchy-tarot, omarchy-horoscope and omarchy-moon.
Any of them can be missing; its page says so.

## Shortcuts

| Key | What it does |
|---|---|
| 1 2 3 4 5 | Today, Garden, Tarot, Horoscope, Moon |
| ↑ ↓ | Look at another deck |
| U | Use the deck |
| L | See the cards large, or go back |
| ← → | Go round the year, or through the large cards |
| ? | Show or hide the shortcuts |
| Q | Quit |

## What is sent where

Nothing, until you search for a town. Then what you typed, and the position of the
town you pick (rounded to about a kilometre), go to [Open-Meteo](https://open-meteo.com).
The forecast is asked for again when you open or return to the window, at most once an
hour. The town is kept in `~/.config/almanac/place.json`; "Forget my town" deletes it.
Open-Meteo's free service is for non-commercial use.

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
- Weather data by [Open-Meteo.com](https://open-meteo.com), CC BY 4.0.
- Astronomy after Jean Meeus, *Astronomical Algorithms*.

The fonts' licenses are beside them in `src/fonts`. The rest is MIT.
