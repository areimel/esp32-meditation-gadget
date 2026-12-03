# Meditation Gadget

Firmware for a Cheap Yellow Display (CYD, ESP32 with a 2.8" 240x320 touch panel)
that runs guided breathing exercises. Pick an exercise on the touch menu, then
follow a calm full-screen animation that paces each breath.

Only compile success is claimed so far. Nothing has been observed on hardware
yet. The pending checks are listed in [TODO.md](TODO.md).

## Exercises

Each exercise has its own scene and three colour themes.

| Exercise | Pattern (seconds) | Scene | Themes |
|---|---|---|---|
| Box breathing | in 4, hold 4, out 4, hold 4 | Tracer: a dot traces a square, one side per phase | Blueprint, Graphite, Mint |
| Fourfold breath | 4-4-4-4 | Lanterns: one lantern per step, swelling with the breath | Amber, Jade, Paper |
| Relaxing breath | in 4, hold 7, out 8 | Tide: the sea rises, stills and ebbs | Lagoon, North Sea, Dusk |
| Coherent breathing | in 5.5, out 5.5 | Bloom: a flower opens on the inhale and folds on the exhale | Rose, Lilac, Citrus |
| Triangle breathing | in 4, hold 4, out 4 | Peak: a sun climbs one slope, rests at the summit, then sets | Dawn, Alpine, Desert |

## Controls

- **Menu:** tap an exercise to open its setup screen. The last one played is
  marked.
- **Setup:** choose the length (1, 3, 5 or 10 minutes), the pace (0.75x, 1x,
  1.25x or 1.5x) and the colour theme, then tap Start. Back returns to the menu.
- **Session:** tap to pause. A paused session shows Resume and End. Tapping
  anywhere other than End resumes. End returns to the menu.
- **Long press** (about 0.6 s) ends the session and shows the done screen.
- **Done:** Again repeats the exercise with the same choices. Back to menu
  returns to the menu.
- The session ends at the end of the breath cycle in which its time runs out.

The last exercise, length, pace and theme of each exercise are remembered in
NVS (flash). They are saved when a session starts, so changes made in setup and
then abandoned are not kept.

## Boards

| Env | Board | Panel | Touch | Backlight | Status |
|---|---|---|---|---|---|
| `cyd` | ESP32-2432S028R / LCDWIKI E32R28T (ESP32-32E, USB-C) | ILI9341 | XPT2046 (resistive) | GPIO 21 | Primary target. Compile-checked; hardware pending |
| `cyd-st7789` | CYD2USB / E32R28T-1 | ST7789, inverted | XPT2046 (resistive) | GPIO 21 | Compile-checked only |
| `cyd-cap` | Guition JC2432W328 | ST7789, inverted | CST820 (capacitive, I2C) | GPIO 27 | Compile-checked only. Untested; pins unverified |

Pins, memory and how to add a board are in [docs/boards.md](docs/boards.md).

## Quick start

Use Python 3.12 for the virtual environment. PlatformIO rejects Python 3.15.

```sh
python3.12 -m venv .venv
.venv/bin/pip install -r requirements.txt
.venv/bin/pio run -e cyd                 # build the primary target
.venv/bin/pio device list                # confirm the port before flashing
.venv/bin/pio run -e cyd -t upload       # flash over USB
bash scripts/check.sh                    # host tests (build every env first)
```

On Windows use `.venv\Scripts\pip`, `.venv\Scripts\pio` and `.venv\Scripts\python`.
The first build downloads the pinned pioarduino platform and TFT_eSPI.
Details are in [docs/getting-started.md](docs/getting-started.md).

## Demo cycle

`-DDEMO_CYCLE=1` skips the menu and loops through all 5 scenes and their 3
themes, 20 seconds each, for on-device visual checks. Add it to `build_flags`
in a local `platformio_override.ini`, not in the committed `platformio.ini`.
A touch-debug build (`-DTOUCH_DEBUG=1`) logs raw touch readings to serial, for
tuning the calibration in `boards/boards.yaml`.

## Configuration

`config.yaml` holds the project name and text, the display brightness, the
touch gesture timing and the default session length and pace. It is validated
on every build, and an invalid value fails the build with the path of the key.
It is compiled into the firmware, so keep secrets out of it. Keys and limits are
in [docs/configuration.md](docs/configuration.md).

## Commands

| Task | Command |
|---|---|
| Build one board | `.venv/bin/pio run -e cyd` |
| List firmware envs | `python scripts/list_envs.py` |
| Host C++ tests | `.venv/bin/pio test -e native` |
| Host and Python tests | `bash scripts/check.sh` |

## Repository layout

```
config.yaml          project, display, gestures and session settings
boards/boards.yaml   board capability table and touch calibration
platformio.ini       shared [env] and one env per CYD variant
lib/                 core, breath, input, board, display, store
src/                 main.cpp (wiring), scenes/ (5 scenes), ui/ (screens, App)
scripts/             config generator, packaging, checks, Python tests
test/                native Unity tests and stubs
docs/                guides; docs/superpowers holds design notes
```

## Docs

| Guide | Contents |
|---|---|
| [Getting started](docs/getting-started.md) | Setup, build, flash and first run |
| [Boards](docs/boards.md) | Board table, pins, memory, adding a board |
| [Configuration](docs/configuration.md) | `config.yaml` keys, limits and generated defines |
| [Modules](docs/modules.md) | Module boundaries and APIs |
| [Flashing](docs/flashing.md) | USB upload, port checks and recovery |
| [Testing](docs/testing.md) | Host tests, Python tests and CI |
| [AGENTS.md](AGENTS.md) | Rules for coding agents |
| [TODO.md](TODO.md) | Pending hardware checks |

The design spec is in
[docs/superpowers/specs/2026-12-03-meditation-gadget-design.md](docs/superpowers/specs/2026-12-03-meditation-gadget-design.md).

License: see [LICENSE](LICENSE).
