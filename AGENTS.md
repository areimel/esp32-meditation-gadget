# Meditation Gadget

## Working agreements

- This is a desk gadget on a Cheap Yellow Display: keep the code small and
  readable, prefer clear modules over extra features, and do not add network
  services, runtime configuration, captive portals or BLE without a request. The
  only runtime state is the saved session choices in NVS.
- Targets are the envs in `platformio.ini`: `cyd` (primary, ILI9341),
  `cyd-st7789` and `cyd-cap` (both untested on hardware), and `native` (host
  tests only). Pinned: pioarduino platform (Arduino-ESP32 3.3.x), TFT_eSPI 2.5.43
  and XPT2046_Touchscreen v1.4. Do not bump pins or versions without a build of
  every env.
- Preserve user changes. Do not push commits unless requested. Use a TODO list
  and focused local commits with descriptive titles and bodies. Keep parallel
  workstreams on distinct files and coordinate shared interfaces.

## Sources of truth

| Fact | Lives in | Never also in |
|---|---|---|
| Project name, tagline, description | `config.yaml` (`project`) | firmware literals beyond the generated `PROJECT_NAME` |
| Brightness, gesture timing, session defaults | `config.yaml` (`display`, `gestures`, `session`) | scene or screen code |
| Version | `git describe --tags --always`, fallback `0.0.0-dev` | `config.yaml` |
| Board capabilities, touch type and calibration | `boards/boards.yaml` | `platformio.ini` |
| Build facts: partitions, TFT driver, pins, SPI | `platformio.ini` | `boards/boards.yaml` |
| Bootloader offset | `scripts/firmware_images.py` | elsewhere |
| Exercise patterns, palettes, icons | `src/scenes/*.cpp` | docs, unless checked against the code |
| Session length and pace choices | `scripts/config/sections/session.py` (limits), `src/ui/Options.h` (UI labels) | a third copy |
| Shell colours (porcelain sky) | `lib/display/src/Theme.h` | scenes |
| Remembered choices | NVS namespace `breathe` via `src/ui/Prefs.cpp` | `config.yaml` |

Known duplication to fix when touched: the minute and pace values are in both
`session.py` and `src/ui/Options.h`. Keep them equal, and move the check into
one place if the duplication grows.

## Global constraints

- **No secrets** in `config.yaml`, tests, fixtures or docs. `config.yaml` is
  compiled into the firmware and its text is public.
- **File size:** every source file stays at or under 300 lines (README at or
  under 250). Anything repeated three or more times becomes a shared helper.
- **Gating:** `lib/display` (`Canvas.cpp`, `Frame.cpp`) is wrapped in
  `#if FEATURE_DISPLAY`, and the touch drivers in `#if BOARD_TOUCH_XPT2046` or
  `#if BOARD_TOUCH_CST820`. Do not rely on `lib_ldf_mode`.
- **Serial:** never block waiting for USB serial. `Serial.begin` is the only
  serial call before the app starts, and logging must never wait on a host.
- **Memory:** there is no PSRAM. The frame is one 240x160 RGB565 sprite
  (76.8 KB) drawn in two strips. Do not add a full-frame sprite or a second
  large buffer without measuring free heap on hardware first.
- **NVS:** keys must be 15 characters or fewer. Writes go through
  `Settings::putU8`, which skips unchanged values, so taps cost no flash wear.
  A normal upload should keep NVS (not yet observed); `erase` clears it. Never change the partition table
  in a way that moves or overlaps NVS, and keep the NVS-overlap guard in
  `scripts/firmware_images.py` passing.
- **Scenes and the overlay band:** the shared player draws the phase word at
  y 222 and the count at y 246, and the progress bar and clock at y 284 to 296.
  Scenes must keep the band y 220..300 calm (no bright or busy detail behind
  text). Check overlay contrast on every palette, especially Tide Dusk.
- **Touch:** `Gesture` fires on release, so the app keeps the last pressed
  point. Long press fires while the finger is still down.
- **Hardware claims:** report hardware behavior as pending unless observed.
  Compile success is the only claim for `cyd-st7789` and `cyd-cap`. For `cyd`,
  claim only what `TODO.md` lists under Observed. Make no battery claims (no
  battery is used).

## Module boundaries

- `lib/core`: `Log.h` and `Every.h`. Pure, no hardware.
- `lib/breath`: `Breath.h` and `Breath.cpp` hold `Pattern`, `Session`,
  `BreathState` and `easeInOut`. Pure, no Arduino or hardware includes,
  host-tested (`test/test_breath`).
- `lib/input/src/Gesture.h`: pure, header-only, host-tested. No Arduino or
  hardware includes.
- `lib/board`: `Board.h` (`begin`, `setBrightness`, `touch`, `tft`),
  `BoardCyd.cpp` (TFT_eSPI init and LEDC backlight), `TouchXpt2046.cpp` and
  `TouchCst820.cpp` (one is compiled, behind `TouchInternal.h`), and
  `TouchMap.h` (pure raw-to-pixel mapping, host-tested). The only place that
  touches the panel, touch controller or backlight pin.
- `lib/display`: `Canvas.{h,cpp}` (strip-rendering canvas, RGB565, fonts),
  `Frame.{h,cpp}` (the 240x160 sprite, two strips per frame), `Draw.{h,cpp}`
  (shared shell widgets and `Rect`), `Theme.h` (shell tokens). Renders a plain
  model. No input logic. Only `Canvas.cpp`, `Frame.cpp` and `BoardCyd.cpp`
  include TFT_eSPI; headers expose no TFT types.
- `lib/store`: `Settings` wraps NVS (`Preferences` and `nvs_*`) for `uint8_t`
  values.
- `src/scenes`: `Scene.h` (the `Scene` and `Palette` contract, 3 palettes per
  scene), one file per scene (`TracerScene.cpp`, `LanternScene.cpp`,
  `TideScene.cpp`, `BloomScene.cpp`, `PeakScene.cpp`) and `Scenes.cpp` (menu
  order). Scenes draw only: no input, no NVS, no state of their own beyond
  animation phase.
- `src/ui`: `Screen.h` (base class), `MenuScreen`, `SetupScreen`,
  `PlayerScreen` (scene, overlay and pause), `DoneScreen`, `App` (routing and
  the `DEMO_CYCLE` loop), `Prefs` (NVS-backed choices) and `Options.h`
  (length and pace tables).
- `src/main.cpp`: wiring only: board touch, then `Gesture`, then `App`, then
  `Frame`.

## Build and validation

Create a Python virtual environment with Python 3.12 and install
`requirements.txt` into it. PlatformIO rejects Python 3.15. The PlatformIO
Python environment must contain PyYAML for the pre-build generator.

- Firmware build: `.venv/bin/pio run -e <env>`. List envs with
  `python scripts/list_envs.py`. On Windows the same tools are
  `.venv\Scripts\pio` and `.venv\Scripts\python`.
- Logic changes: `.venv/bin/pio test -e native` and
  `.venv/bin/python -m unittest discover -s scripts/tests -v`, or both with
  `bash scripts/check.sh`. Build every env first; the packaging tests use
  PlatformIO's esptool.
- Build every env you could have affected (all three CYD envs for shared
  code) and verify a build after integration.
- Keep the README, `docs/`, `config.yaml` comments and the validation limits in
  `scripts/config/sections/*.py` aligned. Do not copy a limit into docs without
  checking the code.
- Do not claim a successful compile proves the display renders, touch maps,
  scenes animate smoothly, pause or long press work, settings persist, or the
  battery, Wi-Fi or Bluetooth behave. None of these is tested by the build.
- Web changes: `web/` is a stale template site and is out of scope for the
  firmware. Its checks still run in CI.

## Flashing safety

Before flashing, run `.venv/bin/pio device list`, reidentify the intended USB
device and confirm it is the classic ESP32 that the env expects. Port names are
examples, not stable identifiers. Close serial monitors before uploading.
Flash only within the user's authorization. Never run `erase` or `upload`
against a device the user has not named. Report physical checks as pending
unless observed or confirmed by the user, and record them in `TODO.md`.

## CodeGraph

In repositories indexed by CodeGraph (a `.codegraph/` directory exists at the repo root), reach for it BEFORE grep/find or reading files when you need to understand or locate code:

- **MCP tool** (when available): `codegraph_explore` answers most code questions in one call — the relevant symbols' verbatim source plus the call paths between them, including dynamic-dispatch hops grep can't follow. Name a file or symbol in the query to read its current line-numbered source. If it's listed but deferred, load it by name via tool search.
- **Shell** (always works): `codegraph explore "<symbol names or question>"` prints the same output.

If there is no `.codegraph/` directory, skip CodeGraph entirely — indexing is the user's decision.
