# Almanac

The day, the garden, the weather and the sky in one window, for Linux and Windows.

![The Today page: the forecast, the month with its holidays and a Douglas fir in the rain](docs/today.png)

Pick your town and Almanac tells you what the day is like, what to do in the garden, which
birds are about, when the tide turns and what is in the sky tonight. No account and no
tracking. What you write in it stays on your computer, and it asks the internet only for
what you turn on: [what it asks for](#what-is-sent-where).

| | |
|---|---|
| ![Weather](docs/weather.png) **Weather** with a barometer and rain radar | ![Garden](docs/garden.png) **Garden** with your own plants and the day's work |
| ![Animals](docs/animals.png) **Animals** seen around your town this month | ![Journal](docs/journal.png) **Journal** of what you saw, when and where |
| ![Rain map](docs/map.png) **Rain map** as terrain | ![Rain map as a metro map](docs/map-metro.png) **Rain map** as a metro map |
| ![Fishing](docs/fishing.png) **Fishing** with light, feeding times and tides | ![Night sky](docs/sky.png) **Night sky** all round you |

**On this page:** [What it stands for](#what-it-stands-for) · [Install](#install) · [The first start](#the-first-start) ·
[What is in it](#what-is-in-it) · [On a television](#on-a-television) · [Good to know](#good-to-know) · [Shortcuts](#shortcuts) · [What is sent where](#what-is-sent-where) ·
[Build](#build) · [Credits and license](#credits-and-license)

## What it stands for

- **It's free,** with no ads, no accounts and nothing to buy.
- **It collects nothing.** There is no Almanac server, and no statistics or crash reports are sent. Your
  journal, plants, charts and settings never leave your computer.
- **It says what it asks for.** [Every service it can contact](#what-is-sent-where) is listed with what it is
  sent, and a test fails if the code can reach one that isn't on the list.

## Install

Everything is on the [latest release](https://github.com/baldurkilgannon/almanac/releases/latest):

| You have | Download | Then |
| --- | --- | --- |
| Windows 10 or 11, 64-bit | `Almanac-Setup.exe` | Open it. Almanac is then in the Start menu. |
| Windows, without installing | `Almanac-Portable.zip` | Unpack it and open `almanac.exe` in the folder. |
| Ubuntu, Fedora or any Linux with [Flatpak](https://flathub.org/setup) and Flathub | `almanac.flatpak` | `flatpak install --user almanac.flatpak` |
| Arch Linux or Omarchy | `almanac-…-x86_64.pkg.tar.zst` | `sudo pacman -U almanac-*-x86_64.pkg.tar.zst` |

A new version is installed the same way, over the old one. Your settings, journal and plants stay.
`SHA256SUMS` on the same page lets you check a download. Or [build it yourself](#build).

**On Windows** the installer isn't signed, so Windows may warn that it doesn't know who made it: choose More info, then
Run anyway. It installs just for you, in `%LOCALAPPDATA%\Programs\Almanac`. Both downloads use the
same files in `%APPDATA%\Almanac`, with the cache in `%LOCALAPPDATA%\Almanac`; these take the place
of the Linux folders named below. Weather keys go in Windows Credential Manager. While there's a
reminder, a second Almanac waits without a window and starts again when you sign in. If you move the
portable copy, open it once in its new place. Close Almanac before updating or uninstalling.
Uninstalling stops reminders and leaves your files alone.

**With Flatpak** the first install also fetches Qt, which is a large download. The Flatpak and the Arch
package each keep their own settings, journal and plants.

## The first start

![The first of four steps: style, size and colors](docs/setup.png)

Four short steps: how it looks, your town, what to show, and which extra lookups you want. Those are all
off until you turn them on, and each says what it sends. You can skip the setup, change every answer later,
or run it again from Settings.

## What is in it

### Outdoors

- **Today:** the next twelve hours and the week, the plants that want water, and the year:
  a month calendar with the holidays of your town's country and the Moon, or the old wheel of the
  year with its eight festivals and feast days, or both, as you choose in Settings. At the right stands a
  tree that grows round your town, in the season, weather and light there now: 28 kinds, from
  dwarf birch to coconut palm. Solstices and equinoxes are worked out on your computer, to within a couple
  of minutes. South of the equator the wheel turns the other way round.
- **Weather:** first today: this hour, the next twelve, sunrise and sunset, a barometer that
  says what its rise or fall usually means, and the rain round your town if you turn it on. Then ten days
  (click one for more) over graphs of every hour: temperature, dew point and what it feels
  like, cloud, humidity, rain, wind and pressure. Point at an hour for its numbers. Choose
  the forecast source, keep links to weather sites, and share the forecast with other programs.
- **Rain map:** live rain and snow over a map of the world. Drag to move, scroll to zoom, and play the past hour.
  Draw it as terrain with hills and rivers, or as a metro map, where the motorways are the lines and the towns their
  stations. Slanted lines show where no radar reaches. The map is part of Almanac and works offline; only the rain is fetched.
- **Garden:**
  - *My plants* says when each of yours wants water, by how thirsty it is, where it stands,
    and the rain and heat since; one notification a day if you like.
  - *The day's work* puts the best watering times and other jobs on a graph from sunrise to
    sunset, with a desktop reminder for any of them.
  - *Grows well here* suggests vegetables, fruit and native plants for the town's climate.
  - Usual frost dates, a rough growing zone, what to sow and plant now, and the old rules
    for planting by the Moon.
- **Animals:** the birds and animals people see most around your town this month, which of
  them are best seen now, and what twenty familiar ones were said to foretell.
- **Journal:** write down what you saw, when and roughly where: an animal, a plant, the sky or
  anything else. The weather of the hour and the Moon go with it. **I saw one** on an
  animal fills in the name.
- **Fishing and Hunting:** the day's light, wind, air pressure and the Moon's feeding
  times (a tradition, not science), tides, and shooting light by the usual half-hour
  rule. No service lists every season, so you enter your own, with a link to the
  official agency of each US state.

### The sky

- **Moon:** tonight's phase, when it rises and sets, and a graph of high and low tide.
- **Night sky:** a dome you look around in. Drag to turn, scroll to zoom, and click or search
  for a star, planet or constellation to follow it through the night; click empty sky to let go.
  A compass shows where you face. **Immerse** puts it on the whole screen, and **Circle** is the round chart held
  overhead. Planet times, meteor showers and eclipses use your computer's time zone. While a
  shower is on, a lit box marks where its meteors seem to come from; the streaks there are for show.

### Tarot and astrology

Today has a card and a horoscope for the day, and both have more on their own pages.

| | |
|---|---|
| ![Tarot](docs/tarot.png) **Tarot** | ![Compatibility](docs/charts.png) **Charts** for two |

- **Tarot:** the card of the day, dealt face down for you to turn over. Every card comes up before any repeats.
  Look through decks. Click a card for its upright and reversed meanings, the
  story behind it, and the planet, sign or element that goes with it.
- **Horoscope:** the day's reading from your own birth chart, with the reasons for each part if you like. It is worked
  out on your computer.
- **Charts:** birth charts for you, your friends and family, and famous people, each with
  its wheel, planets, houses and what they mean. Compare any two for compatibility: spark, warmth,
  talk and staying power against random couples, and the links behind it. Charts with
  a birth time are exact to a few hundredths of a degree.

Not for you? Hide either in Settings, and Fishing or Hunting too.

### The rest

- **Dictionary:** what the holidays, moons, stars, animals, plants, signs, planets, houses, cards
  and garden words mean, by subject or A to Z, each with a link to Wikipedia. **Show a
  picture** fetches one for an animal or plant; **Always show pictures** starts off.
- **Settings:** five styles (Pixel, Plain, Paper, Soft, or the desktop's own corners and font), pixel or
  line pictures, two dozen color themes or a color wheel, eleven title fonts, and the size of
  everything. The desktop itself is never changed. Kept in `~/.config/almanac/look.json`.

| | |
|---|---|
| ![Settings](docs/settings.png) | ![Today in a light theme, with the wheel of the year](docs/light.png) |

The pictures show an invented person in Portland, Oregon, in the Everforest and Flexoki Light themes.

It is in English for now. Every text goes through a catalog, so another language is one
file in `src/i18n`, named by its code and listed in `src/resources.qrc`.

On [Omarchy](https://omarchy.org) it also follows the desktop's theme as it changes, uses
its town if you say so, and sets the tarot, horoscope and moon plugins on the bar. The bar and Almanac show the
same card and horoscope. Everything but the bar's own settings works the same without Omarchy.

## On a television

![The day on one screen: the date, the Moon, the next twelve hours, the week, a Douglas fir in the rain, the card of the day and the wheel of the year](docs/tv.png)

    almanac --tv today.png

This saves the day on one screen as a picture, for a display without a mouse or keyboard, and exits. Run it
from a timer and let the display show the file. `--size 3840x2160` gives another size than 1920x1080; a
16:9 one fits best.

It uses the town, theme, style and fonts you chose in Almanac, and leaves out the card if you hid
the tarot. The card is face up here and stays face down in the
window until you turn it over. If the forecast is an hour old it waits up to 20 seconds for a new one. Without one
it uses the last one saved and says how old it is.

The picture is written whole or not at all, so a display never reads half of one. The exit code is 0 when it is
saved. Otherwise the old picture stays and the reason is on stderr: no town picked yet, no forecast that reaches today, or
a file that can't be written.

It needs no screen, graphics card, D-Bus or keyring, so it runs in a container. Give that one a
home folder with these from yours:

- `~/.config/almanac`: the town and how it looks.
- `~/.config/omarchy` and `~/.local/state/omarchy`: only to follow Omarchy's theme. Or pick a theme in
  Settings.

`~/.cache/almanac` and `~/.local/state/almanac` should be writable and kept between runs, so that there is a
last forecast to fall back on and services aren't asked more than they need to be. A forecast source with a
key finds no keyring there and can only use the last one saved; Open-Meteo and the National Weather Service need none.

## Good to know

Almanac is for information and enjoyment, and comes without any warranty, as the [license](LICENSE) says.

- Forecasts, frost dates, tides, feeding times and light are estimates. The real weather and water can differ.
- It doesn't send storm warnings. In dangerous weather, follow your official weather service.
- Tides are not for navigation.
- Before you hunt or fish, check seasons, limits and legal hours with your state or national agency.
- Look at the Sun only through proper eclipse glasses, and never through binoculars or a telescope.
- Tarot, horoscopes and birth charts are for fun, not advice.

## Shortcuts

| Key | What it does |
|---|---|
| 1 – 9, 0 | Go to a page, in the order of the list |
| , | Settings |
| B | Sidebar with or without names |
| / | Look something up in the dictionary |
| J | The journal |
| I | More about the holiday |
| ↑ ↓ | Another deck, chart, word or night |
| C | One chart, or two compared |
| U | Use the deck |
| L | See the cards one by one, or go back |
| ← → | Go through the holidays or round the wheel, through the cards or the night |
| M | The dome on the whole screen; Escape leaves |
| V | Switch between Dome and Circle, or between terrain and metro on the map |
| ← ↑ → ↓ | Move the map |
| H | The map back to your town |
| Space | Play the past hour of rain |
| N E S W | Face north, east, south or west |
| Shift + ← ↑ → ↓ | Look around the Dome |
| + or − | Zoom in or out in the Dome or on the map |
| F | Hide or show details in the Dome |
| ? | Show or hide the shortcuts |
| Q | Quit |

## What is sent where

Nothing goes to a web service until you ask or enable a feature. Both searches wait
for Search or Enter and need at least two characters. Neither keeps a search history.

| Service | What starts a request and what it sends | What Almanac keeps |
| --- | --- | --- |
| [Open-Meteo town search](https://geocoding-api.open-meteo.com) | One request per submitted town name, up to 80 characters. | Matches in memory. Picking a town saves it in `~/.config/almanac/place.json`. |
| [Open-Meteo forecast](https://api.open-meteo.com) | Picking a town sends its coordinates to two decimal places. Opening or returning to the window checks for a forecast at least an hour old, dated in the future or saved without hours. One request if needed. Try again can ask sooner. `almanac --tv` checks the same way each time it runs. | The last good forecast, ten days of it by the hour, including the past week's rain, in `weather.json` in the app cache. Times follow the town's clock. |
| Other forecast sources | Choosing one under Weather, Sources and sharing: Open-Meteo with a customer key, [OpenWeather](https://openweathermap.org), [Pirate Weather](https://pirateweather.net) or the [US National Weather Service](https://www.weather.gov). It then gets the forecast requests above instead, same rounding, plus your key if it needs one. At most 100 requests a day go to a source with a key. | The forecast, as above. The key goes in Windows Credential Manager or in your Linux keyring through `secret-tool`. If it cannot be saved, the key is forgotten when the app closes. Daily counts are in `~/.local/state/almanac/requests.json`. |
| [RainViewer](https://www.rainviewer.com) radar | Off until you turn it on. While Weather or Rain map is in view it asks for the list of pictures at most every ten minutes, and then for up to twelve squares of the part of the map you look at: the newest rain, and where radars reach. Play asks for the hour before as well. A square is 150 to 300 km wide, or more from further out, so it tells roughly where you look, not your town. The map itself is never asked for. At most 90 requests a minute. | The list and rain squares in `radar` in the app cache, for a day, and where radars reach for a month. Forgetting your town deletes them. Free for personal use. |
| [Open-Meteo archive](https://archive-api.open-meteo.com) | The same checks ask once for twenty complete years of daily lows, highs and rain if the town has no estimates of frost, zone and climate. Same rounding. | Just the estimates in the same cache, until the town changes or the cache is cleared. |
| [NOAA tide predictions](https://tidesandcurrents.noaa.gov) | Show tides, under Moon or Fishing, turns this on. While tides are in view it sends the number of the nearest US tide station, or the one you picked, for eleven days of high and low water. One request about every eight days. The list of stations comes with Almanac, so your town isn't sent. | The times in `tides.json` in the app cache. Turn off deletes them. |
| [Open-Meteo sea levels](https://marine-api.open-meteo.com) | The same switch, for a town outside the US with no NOAA station within 80 km. Sends its coordinates to two decimal places, at most once a day while tides are in view, or once a month for a town inland. | The same file. |
| [iNaturalist sightings](https://www.inaturalist.org) | Look around turns this on. While Animals is in view, up to four requests per attempt send coordinates to one decimal place and a 50 km radius. Birds and other animals each have one query for this month and one for all months. | Two lists in `wildlife.json` in the app cache, reused for the same rounded position and calendar month. Turn off deletes them. |
| iNaturalist descriptions and photos | With Look around on, opening a sighting sends its taxon number to iNaturalist. The same answer gives the photo address. Almanac requests the medium image from `inaturalist-open-data.s3.amazonaws.com` or `static.inaturalist.org` only when a license code and credit are present. | The description and credit stay in the open entry. The image goes in the photo cache. |
| Wikipedia and Wikimedia Commons | **Show a picture** sends the English article title to `en.wikipedia.org` for a page summary and asks `upload.wikimedia.org` for the thumbnail. **Always show pictures** does this on opening animal and plant entries. Neither request includes your location or search text. | The summary and thumbnail share the photo cache. |
| [Wikidata](https://www.wikidata.org) | In Somebody famous, one request for the submitted name and one for the selected result's ID to get a birth date. | Matches in memory. Adding someone saves the chart locally. |

A failed weather or radar request is tried again only while the window is in front, or
when you come back to it; the others wait for you. During one run, successive failures
make Almanac wait at least 1, 5, 15 and then 60 minutes between attempts. A rate limit
(HTTP 429) means at least five minutes. A longer Retry-After wins. Even with
constant returns, a failing forecast or archive can start at most
four times in the first hour, then once an hour. Requests already sent can finish
in the background. Further sightings requests wait until Animals is back in view.

Every request says it is from Almanac, with its version and the address of this page, so that a service
can tell who to ask if something is wrong. It says nothing about you.

Pictures use HTTPS, including redirects. Each download is limited to 3 MB.
Almanac keeps the newest files in `$XDG_CACHE_HOME/almanac/photos` up to 40 MB,
removing the oldest first. Turning off pictures stops automatic lookups. To clear
saved pictures and summaries, delete that folder.

The app cache defaults to `~/.cache/almanac`. Forget my town deletes the town,
weather and sightings. Open-Meteo's free service is for non-commercial use.
The night sky and the birth town search run locally. Your own birth details stay in
`~/.local/state/baldur.horoscope/birth.json`, shared with the horoscope plugin.
Other charts stay in `~/.local/share/almanac/people.json`, readable only by you.
So do the journal and your plants, in `journal.json` beside it; nothing in it is sent
anywhere. On Linux the daily watering notification is a systemd user timer, `almanac-watering`,
which runs `almanac --water` and goes by the last saved forecast. Turning it off removes it.
Wikipedia and source links open in your browser when clicked.

Frost dates come from the lowest temperature of each day in the last twenty years. The
growing zone uses the US hardiness scale, but is an estimate, not the official map.

## The forecast for other programs

With "Save the forecast for other apps" on, each new forecast is written to
`~/.local/state/almanac/weather.json`, readable only by you: `source`, `updated`
(milliseconds since 1970), `now`, `today` and the next twelve `hours`. Temperatures are
in Celsius, rain in millimetres, wind in km/h, `code` is a WMO weather code, and times
are the town's own clock written as if it were UTC. Missing values are left out.

## Decks

"Open decks folder" opens `~/.local/share/almanac/decks` (on Omarchy
`~/.local/share/baldur.tarot/decks`, which the bar uses too). Put a deck's folder there
and it appears in the list. `data/tarot/decks/rider-waite-smith` shows how one is laid
out: `deck.json`, a back, and 78 pictures in `cards`.

## Build

Looking for something in the code? [src/README.md](src/README.md) says what is in each folder.

### Windows

Use the x64 developer PowerShell for Visual Studio 2022, CMake, Ninja and Qt 6.8
or later for MSVC 64-bit. Put Qt's `bin` folder on your path.

    cmake -S . -B build/win -G Ninja -DCMAKE_BUILD_TYPE=Release
    cmake --build build/win --parallel 8
    $env:QT_QUICK_BACKEND = "software"
    ctest --test-dir build/win --output-on-failure
    build/win/almanac.exe

To make both downloads, install NSIS 3 and put `makensis` on your path. From the
same prompt, starting with an empty `build/stage` folder, run

    cmake --install build/win --prefix build/stage
    windeployqt --release --no-compiler-runtime --qmldir src build/stage/almanac.exe
    Copy-Item "$env:VCToolsRedistDir/x64/Microsoft.VC*.CRT/*.dll" build/stage
    Compress-Archive -Path build/stage/* -DestinationPath build/Almanac-Portable.zip -Force
    makensis windows/almanac.nsi

### Linux

    bin/build
    bin/test
    bin/test-asan
    cmake --install build --prefix ~/.local

Needs CMake and Qt 6.6 or later. The tests also need `jq`. `bin/test-asan` runs the same tests
with memory checks, in `build/asan`. Installing also puts the cards, towns and themes in
`share/almanac`. Reminders need systemd and `notify-send`; saving a weather key needs
`secret-tool`. Without them the rest works. On Omarchy the bar is set with
`omarchy bar set`; Almanac never edits its files itself.

## Arch package

    bin/arch

This builds the package for Arch Linux and Omarchy from the release on GitHub, in a clean container
(it needs `podman`), and puts it in `build/arch`. `bin/arch --local` takes the last commit instead.

## Flatpak

    bin/flatpak
    flatpak install --user build/flatpak/almanac.flatpak

This builds the file to [install](#install). Building it
needs `flatpak`, `flatpak-builder` and [Flathub](https://flathub.org/setup) for the runtime.
Its settings, journal and plants are in `~/.var/app/io.github.baldurkilgannon.Almanac`, apart from those of
an Almanac installed another way.

It can't reach systemd, so it keeps its own reminders in `reminders.json`: a second Almanac
without a window waits until each has been shown and then leaves. Desktops that let apps start at
login, such as GNOME and KDE, start it again after a restart; on others, open Almanac once.

## Credits and license

- Titles: [Manaspace](https://zone38.net/font/) by codeman38, after the lettering in *Secret of Mana*.
- Text: [Departure Mono](https://departuremono.com) by Helena Zhang, SIL Open Font License.
- Fonts from [Google Fonts](https://github.com/google/fonts), under the SIL Open Font License: Pixelify Sans,
  VT323, EB Garamond, Inter, Nunito, Lexend, and the signs and planets from Noto Sans Symbols (cut down to those).
- Also under the SIL Open Font License: [Literata](https://github.com/googlefonts/literata),
  [Atkinson Hyperlegible](https://www.brailleinstitute.org/freefont/) by the Braille Institute, and
  [IM Fell English](https://iginomarini.com/fell/) by Igino Marini.
- Planet positions: [Astronomy Engine](https://github.com/cosinekitty/astronomy) by Don Cross, MIT.
- Famous birth dates: [Wikidata](https://www.wikidata.org), CC0. Towns: [GeoNames](https://www.geonames.org), CC BY 4.0.
- Cards: Rider-Waite-Smith, drawn by Pamela Colman Smith in 1909, public domain, scans from Wikimedia Commons.
- Color themes: from Omarchy by David Heinemeier Hansson, MIT (`data/themes/LICENSE.txt`).
- Stars and constellation lines: [d3-celestial](https://github.com/ofrohn/d3-celestial) by Olaf Frohn, BSD
  (`src/sky/SkyData-LICENSE.txt`).
- Animal sightings: [iNaturalist](https://www.inaturalist.org) and the people who share them. Its
  descriptions are from Wikipedia, CC BY-SA.
- Weather data by [Open-Meteo.com](https://open-meteo.com), CC BY 4.0. Rain radar by [RainViewer](https://www.rainviewer.com).
- Map: made with [Natural Earth](https://www.naturalearthdata.com), public domain; `tools/map-data.py` makes `src/rainmap/map` from it.
- Astronomy after Jean Meeus, *Astronomical Algorithms*.

The small pictures are drawn by `tools/pixels.py`.

The fonts' licenses are beside them in `src/fonts`. Almanac itself is
free software under the [GNU General Public License](LICENSE), version 3 or later: use it, change it and share
it, but whoever passes on a changed version has to share its source under the same terms. 0.1.0 and 0.2.0 were
under the MIT License. The starter files from the Omarchy app templates still are ([NOTICE](NOTICE)).
