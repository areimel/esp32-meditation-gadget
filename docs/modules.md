# Modules

The firmware is split into small modules. Pure logic lives in `lib/` and is
host-tested. Hardware is confined to `lib/board` and to the display sources.
Screens and scenes are in `src/`. `src/main.cpp` only wires them together.

## Dependency direction

```
src/main.cpp
  -> lib/board        (touch, panel, backlight)
  -> lib/input        (Gesture)
  -> src/ui           (App and screens)
       -> src/scenes  (Scene registry and the 5 scenes)
       -> lib/breath  (Session, Pattern)
       -> lib/display (Canvas, Frame, Draw, Theme)
       -> lib/store   (Settings, through Prefs)
```

Lower layers never include higher ones. `lib/breath`, `lib/input` and
`lib/core` include no Arduino or hardware headers, so they build on the host.

## `lib/core`

- `Log.h`: `LOG_E`, `LOG_W`, `LOG_I`, `LOG_D`, printed with `Serial.printf`.
  The level comes from `LOG_LEVEL` (default 3, info). Logging never waits on a
  host.
- `Every.h`: `Every(periodMs).due(now)` is true on the first call and then once
  per period. Wrap-safe for `millis()`.

## `lib/breath` (pure, host-tested)

- `Pattern`: `label` (for example `"4-7-8"`), `count` (1 to 4) and `steps[]`.
  Each `Step` has a `Phase` (`In`, `HoldIn`, `Out`, `HoldOut`) and a duration in
  tenths of a second.
- `stepMs(step, pace)` and `cycleMs(pattern, pace)` scale durations by pace.
- `easeInOut(t)`: sine ease, with `t` clamped to 0 to 1.
- `Session`: `start(pattern, lengthMs, pace, nowMs)`, `pause`, `resume`,
  `paused()`, `started()` and `state(nowMs)`. The session length is rounded up
  to whole cycles, so it ends at a cycle boundary.
- `BreathState`: `phase`, `step`, `progress` (0 to 1 within the step), `level`
  (0 to 1 lung fullness, eased), `stepSecsLeft` (rounded up, never 0 while
  running), `elapsedMs`, `totalMs`, `remainingMs`, `cycle`, `paused` and `done`.

## `lib/input`

`Gesture.h` (header-only): `Gesture(debounceMs, doubleMs, longMs)`.

- `setAssigned(dbl, hold)`: the app assigns only `hold`. With `dbl` unassigned,
  a tap fires on release with no wait window.
- `update(rawPressed, now)` returns `GestureEvent` (`NONE`, `SINGLE`, `DOUBLE`,
  `HOLD`). `HOLD` fires while the press is still down.
- `reset(rawPressed, now)` and `cancel()` clear pending state. `pressed()` and
  `holdFired()` report the debounced state.

## `lib/board`

- `Board.h`: `begin(brightness)`, `setBrightness(0..255)`, `touch(Point&)`
  (true while touched, with calibrated and clamped pixels), and `tft()` (an
  opaque `TFT_eSPI*`).
- `BoardCyd.cpp`: TFT_eSPI init in portrait, black fill, LEDC backlight at 5 kHz.
- `TouchXpt2046.cpp` (`BOARD_TOUCH_XPT2046`): XPT2046 on VSPI. Pressures below
  200 are ignored. `-DTOUCH_DEBUG=1` logs raw readings.
- `TouchCst820.cpp` (`BOARD_TOUCH_CST820`): minimal Wire driver. Resets the
  controller, then reads five bytes from register `0x02`. Unverified on hardware.
- `TouchMap.h` (pure): `map(Calib, rawX, rawY, outX, outY)` applies `swap_xy`,
  scales to 240 x 320, then inverts. A min above max runs the axis backwards.
- `TouchInternal.h`: the `board::detail` interface both drivers implement.

## `lib/display`

- `Theme.h`: shell tokens in `theme::` (`BG`, `PANEL`, `INK`, `MUTED`, `LINE`,
  plus `PAD`, `RADIUS`, `ROW_H`, `BUTTON_H`). Scenes use their own palettes.
- `Canvas.{h,cpp}` (needs `FEATURE_DISPLAY`): `gfx::Canvas` draws in absolute
  240 x 320 coordinates into the current strip. `setStrip`, `visible`, `fill`,
  `fillRect`, `fillRoundRect`, `fillCircle`, `fillEllipse`, `fillTriangle`,
  `drawLine`, `wideLine`, `arc`, `vGradient`, `pixel` and `text(s, x, y, Font,
  Color, Align)`, where `y` is the top of the line box. `gfx::hex`, `gfx::mix`
  and `gfx::dim` handle RGB565 colours. Fonts are the FreeSans and FreeSerif
  faces in `Font`.
- `Frame.{h,cpp}` (needs `FEATURE_DISPLAY`): `begin(tft)` allocates the 240 x
  160 sprite and logs the heap. `render(draw)` calls `draw(Canvas&)` for the top
  strip and then the bottom strip, pushing each one.
- `Draw.{h,cpp}`: the `Rect` type (with `contains`) and widgets `background`,
  `panel`, `button`, `segments`, `segmentAt`, `swatches`, `progress`,
  `backChevron`, `caption` and `formatClock`. Widgets draw from a `Rect`, and the
  same `Rect` is used for hit tests.

## `lib/store`

`Settings(namespace)`: `getU8(key, def)` returns `def` when the namespace or key
is missing. `putU8(key, value)` skips the write when the stored value is equal.
Each call opens and closes the namespace. Keys must be 15 characters or fewer.

## `src/scenes`

- `Scene.h`: `Palette` (`name`, `bg`, `bg2`, `primary`, `secondary`, `accent`,
  `ink`) and `Scene` (`title`, `exercise`, `pattern`, `palettes[3]`, `draw`,
  `drawIcon`). `draw(canvas, state, palette, nowMs)` draws the whole frame.
  `drawIcon` fits a 36 x 36 box.
- One file per scene, each defining one `const Scene`. `Scenes.cpp` keeps menu
  order: `scenes::at(i)` with `scenes::COUNT` = 5.
- Scenes draw only. They keep animation state (for example a wave phase), but
  they do not read input or NVS.

## `src/ui`

- `Screen.h`: base class with `enter`, `onTap`, `onLongPress`, `tick`, `draw`,
  `animating()` and the dirty flag (`markDirty`, `clearDirty`).
- `MenuScreen`: five rows. A tap opens the setup for that row.
- `SetupScreen`: back, length, pace, theme and Start. Start saves the prefs and
  opens the player. Other taps change the choice in RAM only.
- `PlayerScreen`: runs the `Session` and draws the scene, then the shared
  overlay (phase word at y 222, count at y 246, progress at y 296, clock at
  y 284). Tap pauses, and a paused screen shows Resume and End. Long press ends
  the session. Completion opens the done screen.
- `DoneScreen`: shows the rounded-up minutes and the exercise, with Again and
  Back to menu.
- `App`: owns the screens, routes input, ticks and drawing, and handles the
  `DEMO_CYCLE` loop. `palette(ex)` returns the saved theme's palette.
- `Prefs`: `last`, `len`, `pace` and `theme[5]`, loaded from NVS namespace
  `breathe` (keys `last`, `len`, `pace`, `theme0` to `theme4`). Defaults come from
  `AppConfig`. `save()` writes on Start.
- `Options.h`: the length and pace tables used by setup and the player.

## Adding a scene

1. Add `src/scenes/<Name>Scene.cpp` with a `breath::Pattern`, three
   `Palette`s, `draw` and `drawIcon`, and a `const Scene`.
2. Register it in `src/scenes/Scenes.cpp`, raise `scenes::COUNT`, and raise
   `Prefs::EXERCISES` with a matching key in `THEME_KEYS` (`src/ui/Prefs.cpp`).
3. Keep the overlay band y 220 to 300 calm, and check contrast on all palettes.
4. Confirm each file stays at 300 lines or fewer, then build all three CYD envs.
