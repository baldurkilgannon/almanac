# Almanac

Today at a glance, and one window for the tarot, horoscope and moon plugins on
the Omarchy bar.

![Today](docs/today.png)

- **Today:** the Moon, the wheel of the year with its eight turning points, and
  the feasts and named moons coming up. Solstices and equinoxes are worked out on
  your computer, to within a couple of minutes. South of the equator the wheel turns the other way
  round; the hemisphere is set on the Moon page.
- **Tarot:** look through decks and pick one.
- **Horoscope and Moon:** change how they look. Changes show on the bar straight away.

![Tarot](docs/tarot.png)

It needs the plugins it sets: omarchy-tarot, omarchy-horoscope and omarchy-moon.
Any of them can be missing; its page says so.

## Shortcuts

| Key | What it does |
|---|---|
| 1 2 3 4 | Today, Tarot, Horoscope, Moon |
| ↑ ↓ | Look at another deck |
| U | Use the deck |
| L | See the cards large, or go back |
| ← → | Go round the year, or through the large cards |
| ? | Show or hide the shortcuts |
| Q | Quit |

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
- Astronomy after Jean Meeus, *Astronomical Algorithms*.

The fonts' licenses are beside them in `src/fonts`. The rest is MIT.
