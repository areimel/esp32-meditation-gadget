# Remaining physical checks

Every item below is pending. The firmware compiles for all three CYD envs and
the host tests pass, which says nothing about the panel, touch, animation,
pause, settings or any other behavior on a device. Mark an item done only with
a date, the board, the firmware version (`git describe`) and who observed it.

Before any flashing: run `.venv/bin/pio device list`, confirm the device is the
expected ESP32, and close serial monitors. Port names are examples.

## Observed

- None yet for the meditation gadget.

## `cyd` (primary target, ILI9341, XPT2046 touch)

- [ ] Panel colours and orientation: portrait 240x320, colours not swapped,
  text upright and not mirrored.
- [ ] Touch calibration: starting values are `x_min` 300, `x_max` 3800,
  `y_min` 250, `y_max` 3800 in `boards/boards.yaml`. Build with
  `-DTOUCH_DEBUG=1`, read the raw corners, then update the constants and the
  `swap_xy` and `invert_*` flags. Check that each menu row and button responds
  at the place it is drawn.
- [ ] Frame rate per scene (Tracer, Lanterns, Tide, Bloom, Peak). The loop caps
  at about 30 fps (33 ms); the achieved rate is not logged yet, so measure it.
- [ ] Boot log shows `heap free=... max block=...` and no `frame sprite alloc
  failed` error. Record the numbers.
- [ ] Each scene in each of its 3 palettes, checked with `DEMO_CYCLE`: motion
  smooth, no flicker, no clipping at the strip boundary (y 160).
- [ ] Overlay text contrast on every palette, especially Tide Dusk (white over
  the purple and teal band). Phase word, count, progress bar and clock must be
  legible.
- [ ] Pause, resume and long press: tap pauses, Resume and End work, a tap
  elsewhere resumes, long press ends and opens the done screen with a sensible
  minute count, Again restarts, and a session ends at the end of a cycle.
- [ ] NVS persistence: last exercise, length, pace and theme survive a power
  cycle. A setup that is backed out of without Start is not saved.
- [ ] Text centring in the Start, Resume, End, Again and Back to menu buttons,
  and in the length, pace and theme segments.
- [ ] Menu icons fit their 36x36 slots and the setup header icon is clear.
- [ ] Backlight level (`display.brightness`, 200) is comfortable.

## `cyd-st7789` (CYD2USB / E32R28T-1, compile-checked only)

- [ ] Inversion: `TFT_INVERSION_ON=1` gives correct colours. If the panel is
  inverted, change the flag in `platformio.ini`.
- [ ] Colour order: `TFT_RGB_ORDER=TFT_RGB` shows red and blue correctly.
- [ ] Touch uses the same XPT2046 pins and calibration as `cyd`; confirm.
- [ ] Backlight on GPIO 21 responds to brightness.

## `cyd-cap` (Guition JC2432W328, untested)

- [ ] CST820 pins are unverified: SDA 33, SCL 32, RST 25. Check against the
  board schematic before any test. The IRQ line (21) is listed but not read by
  the driver.
- [ ] Controller at I2C address 0x15 answers, and touch reads return points.
- [ ] Auto-standby is disabled at boot (reg 0xFE = 0xFF): the first touch after
  several idle seconds still registers.
- [ ] Orientation: the driver uses identity calibration, so check that touch
  matches the display with no swap or invert.
- [ ] Backlight on GPIO 27 responds to brightness.
- [ ] Inversion on the ST7789 panel (`TFT_INVERSION_ON=1`) is correct.

## Later

- [ ] Website update: `web/` still shows the template copy (the ESP32 starter,
  BLE and Wi-Fi features and the old install flow). Rewrite it for the
  meditation gadget once the firmware is validated on `cyd`.
- [ ] Release and packaging: `scripts/package_firmware.py` and the release
  workflow still target the template's web installer. Decide whether to keep,
  rework or remove them.
- [ ] Code cleanup: `buttons` and `battery` are still required fields in
  `boards/boards.yaml` and are written into `index.json`. `gestures.double_click_ms`
  is validated but has no effect (double tap is not assigned). The shell hit
  tests use `Rect` in `Draw.h`, not a separate `Hit.h`. The session minute and
  pace tables are duplicated in `scripts/config/sections/session.py` and
  `src/ui/Options.h`.

## Known limitations

- No battery, sleep or power measurements exist.
- Touch calibration is a starting point only.
- Touch presses with raw pressure below 200 are ignored (`kMinPressure`).
