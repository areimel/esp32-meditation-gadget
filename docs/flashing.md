# Flashing

The firmware is flashed over USB with PlatformIO. There is no browser installer
or over-the-air update in this project. Flashing has not been exercised on
hardware yet; see [../TODO.md](../TODO.md).

## USB upload

```sh
.venv/bin/pio device list                    # identify the board
.venv/bin/pio run -e cyd -t upload
.venv/bin/pio device monitor                 # optional; close it before the next upload
```

- Port names (`/dev/ttyACM0`, `COM5`) are examples, not stable identifiers.
  Reidentify the board after every reconnect.
- Close the serial monitor before uploading.
- Pin a port locally in `platformio_override.ini` (gitignored), for example
  `upload_port = /dev/ttyACM0`. See `platformio_override.ini.example`.
- Pick the env for the board you have: `cyd`, `cyd-st7789` or `cyd-cap`. Nothing
  checks the env against the attached board.
- If the port does not appear, use a data cable and put the board in download
  mode (commonly: hold BOOT while connecting power or pressing reset). The exact
  sequence for these boards is not verified here.
- A normal upload should keep NVS, so the saved exercise, length, pace and theme
  survive. This is not yet observed; it is a pending check.

## Recovery

```sh
.venv/bin/pio run -e cyd -t erase           # erases the whole flash, including NVS
.venv/bin/pio run -e cyd -t upload
```

An erase clears the saved choices, and the defaults from `config.yaml` apply
again. Only erase a device the user has named.
