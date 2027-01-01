# Finding your way in the source

Almanac is C++ behind, for data, files and the network, and Qt Quick (QML) in front, for what you see.
Each part of the app has one folder with both, and the calculations it uses.

`main.cpp` starts everything. `Main.qml` is the window: the sidebar, the list of pages and the keyboard shortcuts.

| Folder | What is in it | Start with |
|---|---|---|
| `today` | The Today page: the calendar, the wheel of the year, its festivals, the tree with its weather and light, and the picture for a television | `AlmanacPage.qml`, `Tv.qml` |
| `weather` | Forecasts and where they come from, the graphs, the barometer, finding a town | `WeatherPage.qml`, `weather.cpp` |
| `rainmap` | The world map, drawn in C++, and the rain radar over it | `MapPage.qml`, `worldmap.cpp`, `radar.cpp` |
| `garden` | Your plants, the day's work, and what grows in which climate | `GardenPage.qml` |
| `animals` | What is seen round the town, from iNaturalist | `AnimalsPage.qml`, `wildlife.cpp` |
| `outdoors` | Fishing and Hunting, which share a page, with seasons and tides | `OutdoorPage.qml` |
| `sky` | The Moon, the night sky and meteor showers | `SkyPage.qml`, `Sky.mjs` |
| `tarot` | Decks, what the cards mean, and the card of the day | `TarotPage.qml` |
| `astrology` | Birth charts, compatibility and the day's horoscope | `ChartsPage.qml`, `astro/Chart.mjs` |
| `journal` | The journal, and the plants and when they were watered | `JournalPage.qml`, `journal.cpp` |
| `dictionary` | The entries, and their pictures from Wikipedia | `DictionaryPage.qml`, `Glossary.qml` |
| `settings` | How everything looks, the color themes, and the first-time setup | `LookPage.qml`, `look.cpp` |
| `ui` | What the pages share: buttons, switches, panels, fonts and the small pictures | `PixelButton.qml` |
| `app` | What the C++ shares: files, requests to services, reminders, translation, and the Omarchy desktop | `requests.h`, `backend.cpp` |
| `fonts`, `i18n` | The fonts, and the texts for translators | `i18n/en.json` |

Some things to know:

- **Adding a file:** C++ files are found by themselves. QML, JavaScript and data files each need a line in
  `resources.qrc`. In the program every file goes by its name alone, so `ui/Panel.qml` is `qrc:/Panel.qml`
  and any page can use it as `Panel`. That is also why imports name no folder, and why names must differ.
- **Made by scripts, so not edited by hand:** `ui/pixels.png` (`tools/pixels.py`), `sky/SkyData.js`
  (`tools/sky-data.py`) and `rainmap/map` (`tools/map-data.py`).
- **By others:** `astrology/astro/lib/astronomy.mjs` is [Astronomy Engine](https://github.com/cosinekitty/astronomy).
- **Asking a service:** only through `app/requests.h`, and only services told of in the main README. A test checks it.
- **Tests:** one file for each folder here, such as `tests/weather_tests.cpp`, and `tests/window_tests.cpp` for the
  whole window. The pretend weather services and desktop are in `tests/support`. `bin/test` runs them all, and
  `bin/test -R weather` one part.
