# Configuration

`config.yaml` is the single source for the project name, display brightness,
touch gesture timing and the default session. `scripts/generate_config.py` checks
it on every build and writes `generated_config.h` into the build directory (not
into the source tree). An invalid value fails the build with the path of the key.

`config.yaml` is compiled into the firmware and published with releases. Never
put secrets in it. Unknown top-level keys are errors, and the only allowed
top-level keys are `project`, `display`, `gestures`, `session` and `schema`.

## Keys

### `project`

| Key | Required | Limits | Default | Use |
|---|---|---|---|---|
| `name` | yes | 1 to 32 printable ASCII characters, trimmed | none | Boot log, `PROJECT_NAME` |
| `tagline` | no | text, at most 120 characters | `""` | Website and `index.json` only |
| `description` | no | text, at most 500 characters | `""` | Website and `index.json` only |

### `display`

| Key | Limits | Default | Use |
|---|---|---|---|
| `enabled` | `true` or `false` | `true` | `FEATURE_DISPLAY` is on only when this is true and the board has a display |
| `brightness` | integer 1 to 255 | `200` | Backlight PWM duty at boot (`DISPLAY_BRIGHTNESS`) |

### `gestures`

Touch timing. The app uses tap (on release) and long press. A tap fires on
release, and a long press fires once the press has lasted `long_press_ms`.

| Key | Limits | Default | Use |
|---|---|---|---|
| `debounce_ms` | integer 1 to 100 | `20` | Press and release must hold this long to count |
| `double_click_ms` | integer 50 to 1000 | `250` | Validated, but has no effect: double tap is not assigned |
| `long_press_ms` | integer 100 to 10000 | `600` | Press length that counts as a long press |

The three values must satisfy `debounce_ms < double_click_ms < long_press_ms`.

### `session`

Defaults for a new install or after erase. The player remembers the last
choices in NVS once a session starts, and those win over these defaults.

| Key | Allowed values | Default | Use |
|---|---|---|---|
| `default_minutes` | `1`, `3`, `5` or `10` | `3` | Initial length (`SESSION_DEFAULT_MINUTES`) |
| `default_pace` | `0.75`, `1.0`, `1.25` or `1.5` | `1.0` | Initial pace (`SESSION_DEFAULT_PACE_PCT`, percent) |

Booleans are rejected for both keys. The same lists appear in
`src/ui/Options.h`; see the duplication note in [../TODO.md](../TODO.md).

### `schema`

Optional path to a `.py` module, relative to `config.yaml`, that adds
project-specific sections. It must follow the section contract below. The
project does not use one today.

## Section contract

Each module in `scripts/config/sections/` exposes:

| Name | Meaning |
|---|---|
| `KEY`, `REQUIRED`, `DEFAULT` | Top-level key, whether it must be present, value used when absent |
| `INCLUDES` | C++ includes added to the generated header |
| `validate(value, ctx)` | Return the validated value, or raise `ConfigError(path, message)` |
| `emit(cfg, ctx)` | Return lines placed inside `namespace AppConfig` |
| `features(cfg, ctx)` | Optional; return `{FEATURE_X: bool}` |

Helpers (`fields`, `integer`, `boolean`, `cstr`, `ConfigError`) are in
`scripts/config/core.py`.

## Generated defines

`scripts/platformio_config.py` runs the generator before each build.

Inside `namespace AppConfig` (from `config.yaml`): `PROJECT_NAME`,
`DISPLAY_BRIGHTNESS`, `DEBOUNCE_MS`, `DOUBLE_CLICK_MS`, `LONG_PRESS_MS`,
`SESSION_DEFAULT_MINUTES`, `SESSION_DEFAULT_PACE_PCT`.

As compiler defines (from the board row, `scripts/config/boards.py`):

- Strings: `APP_BOARD_ID`, `BOARD_LABEL`, `FIRMWARE_VERSION`.
- Board: `BOARD_HAS_DISPLAY`, `BOARD_PANEL_ILI9341`, `BOARD_PANEL_ST7789`,
  `BOARD_BL_PIN`, `BOARD_TOUCH_XPT2046`, `BOARD_TOUCH_CST820`, and one
  `BOARD_TOUCH_<KEY>` per touch field (for example `BOARD_TOUCH_X_MIN`).
- Features: `FEATURE_DISPLAY`, as 0 or 1.

`FIRMWARE_VERSION` is `git describe --tags --always`, or `0.0.0-dev` outside a
git checkout. There is no version in `config.yaml`.
