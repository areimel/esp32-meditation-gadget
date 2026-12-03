# Testing

Host tests cover the pure logic: the breathing session, the gesture state
machine, the touch mapping and the periodic gate. Python tests cover the config
validation, the board table, the env list and the packaging code. The firmware
build is a compile check only. Nothing in this project is tested on the device
by automation.

## Commands

```sh
.venv/bin/pio test -e native                                  # C++ host tests
.venv/bin/python -m unittest discover -s scripts/tests -v     # Python tests
bash scripts/check.sh                                         # both
```

`check.sh` prefers the tools in `.venv/bin` and falls back to the ones on `PATH`
(as in CI). Build every env first (`cyd`, `cyd-st7789`, `cyd-cap`): the
packaging tests use the esptool that PlatformIO provides.

## Native tests (`test/`)

Built with Unity for the `native` env, with `-std=gnu++17` and `test/stubs/Arduino.h`.
`lib_ignore = board, display, store` keeps hardware libraries out. The tests
include headers directly.

| Test | Covers |
|---|---|
| `test_breath` | Ease endpoints, step and cycle durations with pace, box phases, rounding of the session to whole cycles, levels, seconds left in a step, pause and resume, a finished session freezing, clock wrap and an unstarted session |
| `test_gesture` | Taps without assignments, hold firing once, a release before the threshold tapping, the double window, a second press that holds, `reset`, `cancel` in each state, per-instance assignments and changing assignments mid-gesture |
| `test_touch_map` | Identity and scaled mapping, clamping, reversed min and max, invert, swap before ranges and a degenerate range |
| `test_every` | One event per period, and no break at a `millis()` wrap |

## Python tests (`scripts/tests/`)

| File | Covers |
|---|---|
| `test_config_core.py` | YAML loading (duplicate and non-string keys, UTF-8), field checks, integer bounds, C string escaping, write-if-changed, unknown and missing sections, the optional schema hook |
| `test_sections.py` | Defaults and bounds for `project`, `display`, `gestures` and `session`, the gesture ordering rule, and that removed sections are unknown keys |
| `test_boards.py` | The real `boards/boards.yaml` rows, the `BOARD_*` macros for `cyd` and `cyd-cap`, unknown keys with paths, invalid values and an unknown board |
| `test_platformio_envs.py` | `default_envs` matches `list_envs.py`, aliases and `native` are excluded, and every firmware env has a board row |
| `test_packaging.py` | Bootloader offsets, NVS overlap guard, image checks, atomic output and `index.json` shape. This is the packaging code that CI runs as a dry run |

Fixtures for the packaging tests are in `packaging_support.py` and `support.py`.

## CI

`.github/workflows/ci.yml` runs on pull requests and on pushes to `main`:

- `envs`: lists the firmware envs from `scripts/list_envs.py`.
- `build`: builds each env in a matrix.
- `test`: builds every env, runs `bash scripts/check.sh`, then runs the packaging
  dry run into a temporary directory.
- `web`: runs `npm ci`, `npm run check`, `npm test` and `npm run build` in `web/`.
  The site is a stale template copy (see [../TODO.md](../TODO.md)).

The release workflow repeats the build and checks for a tagged version. It still
publishes the packaged bundle and the site, and needs review (see TODO).

## Before you claim something works

A green build or test run shows the code compiles and the host logic is
correct. It does not show that:

- the panel shows correct colours and orientation,
- touch maps to the drawn buttons,
- a scene animates at a usable frame rate, or the overlay text is legible,
- pause, resume and long press behave on the device,
- saved choices survive a reboot.

Report those as pending until someone observes them, and record the result in
[../TODO.md](../TODO.md).
