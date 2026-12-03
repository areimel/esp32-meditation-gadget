# ESP32 Meditation Gadget: CYD breathing-animation firmware

## Context
This repo is a fresh copy of the ESP32 starter template, which ships as a BLE HID keyboard (M5 StickS3, WiFi/Improv/OTA, macro example). The user wants it turned into a **desk "reset" gadget** on a Cheap Yellow Display (ESP32-32E, 2.8" 240x320, touch). It shows a touch main menu with **5 guided breathing exercises**, and each exercise has its own animated design and **3 colour-theme variants**. Scope is firmware only; the website is a later session.

Decisions made with the user:
- **Strip to CYD only.** Delete BLE HID, WiFi/Improv/OTA, the macro example, M5 envs and the S3/C3 envs.
- **Rendering library: TFT_eSPI** (user's pick over keeping M5GFX). M5GFX/M5Unified/NimBLE are dropped.
- **Board support for several CYD variants**, chosen at build time:

  | env | board | panel | touch | backlight |
  |---|---|---|---|---|
  | `cyd` | ESP32-2432S028R / LCDWIKI E32R28T (user's USB-C ESP32-32E) | ILI9341 | XPT2046 on its own SPI (CLK 25, MOSI 32, MISO 39, CS 33, IRQ 36) | 21 |
  | `cyd-st7789` | CYD2USB / E32R28T-1 | ST7789 (invert on) | same XPT2046 | 21 |
  | `cyd-cap` | Guition JC2432W328 | ST7789 | CST820 over I2C (pins to verify; likely SDA 33, SCL 32, RST 25) | 27 |

  The display SPI is the same on all of them: SCK 14, MOSI 13, MISO 12, CS 15, DC 2, RST tied to EN. Only `cyd` can be checked on hardware. For the other two, compile success is the only claim.
- **Controls:** tap to pause/resume, a session length picker, pace adjustment, a colour theme picker per exercise, and remembering the last choices in NVS.
- **Use case: desk reset.** Crisp, fairly bright visuals; short sessions (1/3/5/10 min); return to the menu when done.

## Exercises and scenes (5)

| # | Exercise | Pattern (s) | Scene | Concept |
|---|---|---|---|---|
| 1 | Box breathing | in 4, hold 4, out 4, hold 4 | **Tracer** | A glowing dot traces a square, one side per phase, and the traced side stays lit |
| 2 | Fourfold breath | 4-4-4-4 | **Lanterns** | Four lanterns in a row light one per phase. Inhale brightens, exhale dims, holds flicker softly |
| 3 | 4-7-8 relaxing | in 4, hold 7, out 8 | **Tide** | The water level rises, the surface stills, then it ebbs. A sine wave surface sits over a gradient sea |
| 4 | Coherent breathing | in 5.5, out 5.5 | **Bloom** | A ring of petals (rotated ellipses) opens and closes around a centre |
| 5 | Triangle breathing | in 4, hold 4, out 4 | **Peak** | A sun climbs one side of a mountain triangle, rests at the peak, then sets down the other side |

Each scene supplies its name, pattern, 3 palettes, a small `drawIcon()` for the menu, and `draw(canvas, BreathState, palette)`. On every scene, the phase word ("Breathe in", "Hold", "Breathe out") and a seconds count are drawn by the shared player overlay, not by the scene.

## Visual system (frontend-design pass)
- **Shell (menu, setup, done):** a cool, light "porcelain sky" base, not a dark theme with an acid accent and not cream. Tokens: bg `#E9EFF5`, panel `#FFFFFF`, ink `#1F2B45`, muted `#71819C`, line `#C9D3E0`. The shell has no accent of its own. Each menu row and the setup screen borrow the accent of the selected exercise's active palette, so colour belongs to the exercises.
- **Type:** TFT_eSPI FreeFonts. FreeSerifItalic is used for exercise names, as a calm and distinctive voice. FreeSans/FreeSansBold is used for UI text and counts. Text is sentence case, with no all-caps labels and no decorative numbering.
- **Scenes:** full-bleed, each with its own world, with 3 variants each (exact hexes are the builder's call, keeping contrast for the overlay text). For example: Tracer has Blueprint / Graphite / Mint; Tide has Lagoon / North Sea / Dusk; Bloom has Rose / Lilac / Citrus; Peak has Dawn / Alpine / Desert; Lanterns has Amber / Jade / Paper.
- **Motion:** easing (sine in-out) on inhale and exhale, near-still holds, and no gratuitous effects. One memorable element per scene.

Screen sketches (portrait 240x320):
```
 Menu                     Setup (Tide)            Player                 Done
+----------------+      +----------------+     +----------------+     +----------------+
| Breathe        |      | < Tide         |     |                |     |                |
|[ic] Box breath |      |  4-7-8 relaxing|     |  ~~~ scene ~~~ |     |  Session done  |
|     4-4-4-4    |      | Length 1 3 5 10|     |                |     |   5 minutes    |
|[ic] Fourfold   |      | Pace  - 1.0x + |     |   Breathe in   |     |                |
|[ic] 4-7-8      |      | Theme o o o    |     |       3        |     | Tap to return  |
|[ic] Coherent   |      | [   Start    ] |     | ====------ 2:41|     |                |
|[ic] Triangle   |      |                |     | tap = pause    |     |                |
+----------------+      +----------------+     +----------------+     +----------------+
```
The menu pre-selects the last-played exercise. Pausing shows an overlay with Resume and End.

## Architecture

**Rendering:** there is no PSRAM, so a full 240x320 16-bit sprite (150 KB) is not used. A single `TFT_eSprite` of 240x160 (76.8 KB) renders each frame in two strips (top, then bottom). Scenes draw through a thin **`Canvas` wrapper** (`lib/display/Canvas.h`) that holds the sprite plus a strip y-offset and exposes about 15 primitives (fillRect, fillCircle, fillTriangle, fillEllipse, drawLine/wide line, arcs, gradient fill, text). This gives each scene absolute 240x320 coordinates while keeping the offset maths in one place. The target is about 25 fps. If profiling needs it, DMA push (`pushImageDMA`) with two 240x80 ping-pong sprites can be swapped in behind the same API.

**Module layout** (each file 300 lines or fewer):
- `lib/core`: `Log.h` and `Every.h` are kept.
- `lib/breath` (**new, pure, host-tested**):
  - `Pattern.h`: phases `{kind: In|HoldIn|Out|HoldOut, seconds}`, scaled by pace.
  - `Session.h`: elapsed time, pause and resume, target length. It finishes at the end of the cycle in which the time runs out and returns a `BreathState` with phase, phase progress 0..1, eased level 0..1, seconds left in phase, total remaining and done.
  - `Ease.h`.
- `lib/input`:
  - `Gesture.h` is kept and reused for touch press/release, giving tap and long-press.
  - New pure `Hit.h` covers rect hit tests and button layout.
- `lib/board`:
  - `Board.h` has `begin()`, `update()`, `touch(Point&)`, `setBacklight(pct)` and `TFT_eSPI& tft()`.
  - `BoardCyd.cpp` is the TFT_eSPI init plus the LEDC backlight.
  - `TouchXpt2046.cpp` is gated on `BOARD_TOUCH_XPT2046`. It uses PaulStoffregen XPT2046_Touchscreen on a second `SPIClass(VSPI)` with the CYD pins, and raw-to-screen calibration constants come from boards.yaml.
  - `TouchCst820.cpp` is gated on `BOARD_TOUCH_CST820`. It is a minimal Wire driver.
  - `BoardM5.cpp` and `BoardGpio.cpp` are removed.
- `lib/display`:
  - `Theme.h` holds the shell tokens.
  - `Canvas.{h,cpp}` is the strip wrapper.
  - `Frame.{h,cpp}` renders a draw callback in 2 strips and pushes it.
  - `Draw.{h,cpp}` holds shared widgets: centred text, pill button, segmented choice row, swatch row, progress bar, back chevron.
- `lib/store`: `Settings` is kept and extended with the last exercise, length index, pace index, and theme index per exercise.
- `src/scenes/`:
  - `Scene.h` is the interface plus the `Palette` struct.
  - There is one file per scene: `TracerScene.cpp`, `LanternScene.cpp`, `TideScene.cpp`, `BloomScene.cpp`, `PeakScene.cpp`.
  - `Scenes.cpp` is the registry.
- `src/ui/`:
  - `Screen.h` is the interface (`enter`, `onTap`, `tick`, `draw`).
  - The screens are `MenuScreen`, `SetupScreen`, `PlayerScreen` (scene + overlay + pause) and `DoneScreen`.
  - `App.{h,cpp}` routes between screens and persists settings.
- `src/main.cpp`: wiring only: board, touch, app, frame.

**Config and build plumbing:**
- `config.yaml` keeps `project` and `display` (brightness). A new `session` section has default length and pace, validated in `scripts/config/sections/session.py`. The `ble`, `wifi`, `ota`, `buttons` and `gestures` sections are removed or replaced. The tap and long-press timings stay in `gestures` if it is still used for touch.
- `boards/boards.yaml`: there are 3 CYD rows with `panel`, `touch`, `backlight_pin`, `invert` and touch calibration. `scripts/config/boards.py` emits `BOARD_PANEL_*`, `BOARD_TOUCH_*`, `BOARD_BL_PIN` and calibration macros.
- `platformio.ini`:
  - Envs are `cyd`, `cyd-st7789`, `cyd-cap` and `native`.
  - `lib_deps` are `bodmer/TFT_eSPI` (pinned) and `paulstoffregen/XPT2046_Touchscreen` (pinned).
  - TFT_eSPI is configured entirely by build flags: `USER_SETUP_LOADED`, the driver define, the pins, `USE_HSPI_PORT`, `SPI_FREQUENCY=40000000` and `LOAD_GFXFF`/`SMOOTH_FONT`.
  - `build_src_filter` is removed, so the default includes `src/ui` and `src/scenes`.
- `scripts/list_envs.py`, `test_platformio_envs.py`, the CI matrix and the packaging scripts should keep working, since they read the env list. Python tests for the removed sections get deleted. `firmware_images.py` already maps ESP32 to 0x1000.
- Docs are updated: `AGENTS.md` (targets, module boundaries), `README.md` (250 lines or fewer), and `TODO.md` (pending hardware checks).

## Builder-check corrections (adopted)
- **Strip-down reach:**
  - `button_count` moves from `sections/buttons.py` into `scripts/config/boards.py`; `package_firmware.py` imports it.
  - Remove the secrets/OTA machinery: `SECRET_KEYS`, `secrets.example.yaml`, `test_packaging_secrets.py`, and the Improv wait in packaging.
  - Delete `sections/{ble,wifi,ota,buttons,keys}.py` plus their tests. Rewrite `test_sections.py`. Update `test_platformio_envs.py`. `test_config_core.py` uses `project` as the missing required section.
  - Packaging fixtures (`packaging_support.py`) get their own synthetic boards.yaml, which keeps an S3 row so the 0x0 bootloader-offset test still has coverage.
  - Delete `lib/board/src/BootHold.h`, `lib/display/src/Display.*`, `src/StatusView.*`, the NimBLE stubs, `test_boot_hold` and the macro tests.
- **`index.json`:** keep `boards[].buttons` (0), `display` and `battery`. Web is out of scope this session (user's call); a stale web copy is acceptable.
- **`platformio.ini`:** delete `build_src_filter`; the default recurses into `src/ui` and `src/scenes`. Native env: `lib_ignore = board, display, store`, and drop the examples include and `-DFEATURE_BLE_HID`.
- **Touch tap:** `Gesture` fires on release, so the board/app keeps the last pressed point. NVS keys must be 15 characters or fewer.
- **TFT_eSPI** (kept by the user):
  - **First task is a compile spike:** a minimal `cyd` env drawing a sprite on the pinned core.
  - Flags: `USER_SETUP_LOADED`, `ILI9341_2_DRIVER`/`ST7789_DRIVER`, `USE_HSPI_PORT`, `LOAD_GFXFF`, `DISABLE_ALL_LIBRARY_WARNINGS`. No `SMOOTH_FONT`, no DMA at first.
  - Touch uses `XPT2046_Touchscreen` with `SPIClass(VSPI).begin(25,39,32,33)`.
  - Take the starting calibration constants from the user's sibling project `/home/alec/code_projects/personal-projects/Pigtail-CYD` (read-only reference).
  - `Canvas.h` exposes no TFT_eSPI types; only `Canvas.cpp`/`Frame.cpp`/`BoardCyd.cpp` include it.
- **`cyd-cap`** is included and marked untested in TODO.md.
- **Every commit builds.** The strip-down and the new CYD targets land in the same workstream, with a stub `main.cpp`, so there is never a commit without a buildable env.
- **Only the orchestrator runs `pio`** (one shared `.pio` directory). Agents write code; I build, fix compile errors with them, and commit.
- **Docs agent also rewrites `docs/*.md`** (boards, configuration, flashing-and-ota, modules, getting-started).
- **Scenes:** all 5 go to Sonnet agents. A compile-time `DEMO_CYCLE` flag loops through the scenes for on-device visual checks.

## Execution (parallel workstreams, subagents, about 15 commits)
The orchestrator (me) keeps a TodoWrite list and owns shared interfaces (`Scene.h`, `Screen.h`, `Canvas.h`, `BreathState`), integration, all `pio` runs and **all commits**. Subagents never commit or build. Every agent edits only its own files.

| Wave | Workstream | Agent | Commit(s) |
|---|---|---|---|
| 0 | Write the spec to `docs/superpowers/specs/2026-12-03-meditation-gadget-design.md`; create `.venv` | me | 1. Add meditation gadget design spec |
| 0 | TFT_eSPI compile spike (throwaway) | me | none |
| 1a | Strip the template and add CYD targets together (see corrections), with a stub `main.cpp` | Sonnet | 2. Remove BLE HID, networking and macro example · 3. Replace template targets with CYD board variants |
| 1b | `lib/breath` Pattern/Session/Ease + native Unity tests (TDD) | Sonnet | 4. Add pure breathing session engine with tests |
| 1c | Shared interfaces: `Scene.h`, `Screen.h`, `Canvas.h`, `Theme.h` | me | 5. Define scene, screen and canvas interfaces |
| 2a | `BoardCyd.cpp` (TFT init, backlight) + `TouchXpt2046.cpp` + `TouchCst820.cpp` | Sonnet | 6. Add CYD display init and touch drivers |
| 2b | `Canvas.cpp`, `Frame`, `Draw` widgets + `Hit.h` (+ native test) | Sonnet | 7. Add strip renderer and shared draw widgets |
| 2c | `session` config section + tests; Settings extension | Haiku | 8. Add session config and persisted preferences |
| 3a–e | One scene each: Tracer, Lanterns, Tide, Bloom, Peak (3 palettes + icon) | 5 Sonnet | 9. Add Tracer and Lanterns scenes · 10. Add Tide scene · 11. Add Bloom and Peak scenes |
| 3f | UI screens + App router | Sonnet | 12. Add menu, setup, player and done screens |
| 4 | Integrate `main.cpp` (+ `DEMO_CYCLE`), build all envs, fix | me | 13. Wire app into main and build all CYD envs |
| 4 | Docs: AGENTS.md, README, docs/*.md, TODO.md hardware checklist | Haiku | 14. Update docs for the meditation gadget |
| 4 | Independent code review (bugs + 300-line/DRY audit), then fixes | Sonnet reviewer | 15. Address review findings |

That is about 14 agents in total. Waves 1a/1b/1c run concurrently after the spike. Wave 2 starts after 1a lands, and wave 3 after 1c and 2b.

## Risks to check early
- TFT_eSPI on Arduino-ESP32 3.3.x (pioarduino). This is known to be fine on classic ESP32, but it must be confirmed in the first `pio run -e cyd`. Fallback: pin the TFT_eSPI fork/commit with the core 3 fixes.
- Heap: 76.8 KB sprite plus TFT/touch on a 520 KB-SRAM ESP32 with no BT/WiFi should fit. Log free heap and the largest free block at boot.
- CST820 pins and calibration for `cyd-cap` are unverified, and are marked pending in TODO.md.

## Verification
- `.venv/bin/pio test -e native` covers the breath engine, Gesture, Hit and Every.
- `.venv/bin/python -m unittest discover -s scripts/tests -v` covers config sections, boards and env list.
- `.venv/bin/pio run -e cyd`, `-e cyd-st7789` and `-e cyd-cap` all build; check flash/RAM usage in the output.
- `bash scripts/check.sh`, plus the packaging dry run as in CI.
- `wc -l` audit: every source file must be 300 lines or fewer.
- Hardware (the user, `cyd` env only, after re-identifying the port via `pio device list`): flash, then check that touch maps correctly, each scene animates smoothly, pause/resume works, and settings persist across a reboot. Record the results in TODO.md as pending until observed.
