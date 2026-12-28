# Almanac

One window for the tarot, horoscope and moon plugins on the Omarchy bar: look
through tarot decks and pick one, change how the horoscope looks, and set your
hemisphere. Changes show on the bar straight away.

![The tarot page](docs/almanac.png)

It needs the plugins it sets: omarchy-tarot, omarchy-horoscope and omarchy-moon.
Any of them can be missing; its page says so.

## Shortcuts

| Key | What it does |
|---|---|
| 1 2 3 | Tarot, Horoscope, Moon |
| ↑ ↓ | Look at another deck |
| U | Use the deck |
| L | See the cards large, or go back |
| ← → | Go through the large cards |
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
`omarchy bar set`; Almanac never edits Omarchy's files itself. MIT.
