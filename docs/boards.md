# Boards

Three Cheap Yellow Display (CYD) variants share one firmware. Each PlatformIO
env selects a row of `boards/boards.yaml` (`custom_board`, default: the env
name) and its TFT_eSPI flags in `platformio.ini`. Only `cyd` is the primary
hardware target. The other two are compile-checked only, and `cyd-cap` is
untested. Nothing here is a claim that a board works; see [../TODO.md](../TODO.md).

## Board table

| Env | Label | Panel | Touch | Backlight | Hardware status |
|---|---|---|---|---|---|
| `cyd` | ESP32-2432S028R / LCDWIKI E32R28T | ILI9341 | XPT2046, resistive | GPIO 21 | Primary target; pending hardware checks |
| `cyd-st7789` | CYD2USB / E32R28T-1 | ST7789, inverted, RGB order | XPT2046, resistive | GPIO 21 | Compile-checked only |
| `cyd-cap` | Guition JC2432W328 | ST7789, inverted | CST820, capacitive | GPIO 27 | Compile-checked only; untested; pins unverified |

## Capability table (`boards/boards.yaml`)

| Field | Value | Notes |
|---|---|---|
| `label` | text | Shown in the boot log |
| `chip` | `ESP32` | Text only |
| `buttons` | `0` | Required by the validator (0 to 8) but unused |
| `display` | `true` | Enables `FEATURE_DISPLAY` with `display.enabled` |
| `battery` | `false` | Required by the validator but unused |
| `panel` | `ili9341` or `st7789` | Documents the panel. The driver comes from `platformio.ini` |
| `backlight_pin` | 0 to 48 | Driven by LEDC PWM, 5 kHz, 8-bit |
| `touch.type` | `xpt2046` or `cst820` | Selects `TouchXpt2046.cpp` or `TouchCst820.cpp` |

`xpt2046` takes `sclk`, `mosi`, `miso`, `cs`, `irq` (pins 0 to 48), calibration
`x_min`, `x_max`, `y_min`, `y_max` (raw values 0 to 4095), and the booleans
`swap_xy`, `invert_x`, `invert_y`. `cst820` takes `sda`, `scl`, `rst`, `irq`
(pins 0 to 48). Unknown keys are errors reported with their path.

## Pins

| Function | Pins | Notes |
|---|---|---|
| Display SPI (HSPI) | SCK 14, MOSI 13, MISO 12, CS 15, DC 2 | RST is -1 (tied to EN). Write 40 MHz, read 20 MHz |
| XPT2046 touch (VSPI) | CLK 25, MOSI 32, MISO 39, CS 33, IRQ 36 | `cyd` and `cyd-st7789` |
| CST820 touch (I2C) | SDA 33, SCL 32, RST 25, IRQ 21 | `cyd-cap`, 400 kHz, address 0x15. Not verified on hardware |
| Backlight | GPIO 21, or GPIO 27 on `cyd-cap` | Brightness 0 to 255 |

The display pins are TFT_eSPI build flags in `platformio.ini`. The touch and
backlight pins come from `boards/boards.yaml`.

## Build facts (`platformio.ini`)

- Platform: pioarduino 55.03.312-1 (Arduino-ESP32 3.3.x), board `esp32dev`,
  partitions `huge_app.csv`.
- Libraries: `bodmer/TFT_eSPI@2.5.43` and `XPT2046_Touchscreen` v1.4.
- Panel drivers: `ILI9341_2_DRIVER` for `cyd`; `ST7789_DRIVER` for the other
  two. `TFT_INVERSION_ON` is set for `cyd-st7789` and `cyd-cap`.
  `TFT_RGB_ORDER=TFT_RGB` is set only for `cyd-st7789`.
- `DISABLE_ALL_LIBRARY_WARNINGS` and `LOAD_GFXFF` are shared.

## Memory

- Frame sprite: 240 x 160 pixels at 16 bits, 76,800 bytes (76.8 KB), created
  once at boot. The full 240 x 320 frame (150 KB) is never allocated, because
  the board has no PSRAM.
- At boot the firmware logs `heap free=... max block=...` before allocating
  the sprite. Those numbers are pending hardware observation.
- Flash and RAM sizes from the build output are not recorded here. Read them
  from `.venv/bin/pio run -e <env>` for the current build.

## Adding a board

1. Add a row to `boards/boards.yaml` with every field in the table above.
   Set `buttons: 0` and `battery: false`, because the validator still requires
   them.
2. Add an `[env:<name>]` to `platformio.ini` that uses `cyd_common`, the
   matching panel driver and any inversion or RGB-order flags. Add it to
   `default_envs`. `scripts/tests/test_platformio_envs.py` checks that the envs
   and `default_envs` match the board table.
3. If the touch controller is new, add a driver behind `BOARD_TOUCH_*` in
   `lib/board` and a touch type in `scripts/config/boards.py`.
4. Build the env and run `.venv/bin/python -m unittest discover -s scripts/tests -v`.
5. Add the board's pending checks to [../TODO.md](../TODO.md). Do not claim
   hardware behavior from a compile.
