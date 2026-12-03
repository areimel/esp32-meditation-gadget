# Getting started

Build the firmware for the CYD, flash it over USB and check the first run. The
hardware steps are pending until observed; see [../TODO.md](../TODO.md).

## 1. Set up tools

```sh
python3.12 -m venv .venv
.venv/bin/pip install -r requirements.txt   # PlatformIO 6.2.0 and PyYAML
```

Use Python 3.12. PlatformIO rejects Python 3.15. On Windows use
`.venv\Scripts\pip` and `.venv\Scripts\pio`. The Python that runs PlatformIO
must have PyYAML, because the pre-build generator imports it. The first build
downloads the pinned pioarduino platform, TFT_eSPI and XPT2046_Touchscreen.

## 2. Build

```sh
.venv/bin/pio run -e cyd
```

The other envs are `cyd-st7789` and `cyd-cap`. All three build from the same
sources, with different panel and touch flags (see [boards.md](boards.md)).

A build fails with `Configuration error:` if `config.yaml` or `boards/boards.yaml`
is invalid. The message names the key path.

## 3. Flash and watch the log

```sh
.venv/bin/pio device list                 # identify the board first
.venv/bin/pio run -e cyd -t upload
.venv/bin/pio device monitor              # close it again before the next upload
```

Confirm the port before each upload. Details and recovery are in
[flashing.md](flashing.md).

The boot log prints the project name, the firmware version and the board
label from `boards/boards.yaml`, as `Meditation Gadget <version> on <label>`. The
firmware also logs `heap free=... max block=...` before it creates the frame
sprite. The log never waits for a host.

## 4. First run

1. The menu shows the 5 exercises. The last one played is marked (Box breathing
   on a fresh install).
2. Tap an exercise. On the setup screen pick the length, pace and theme, then
   tap Start.
3. The session starts. Tap to pause, tap again to resume, or long press to end.
4. When the time runs out, the done screen appears. Again repeats the session.
   Back to menu returns to the menu.

The choices are saved to NVS when a session starts. Check that they survive a
reboot.

## 5. Visual check mode

To cycle through every scene and theme without touching the screen, add
`-DDEMO_CYCLE=1` to `build_flags` in a local `platformio_override.ini`. Each
scene and theme runs for 20 seconds, at the longest session length. Remove the
flag before normal use.

## 6. Edit the config

Change `config.yaml` (brightness, gesture timing, default session), rebuild and
flash. Valid values and limits are in [configuration.md](configuration.md).
