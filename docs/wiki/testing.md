# Testing

Build and test commands are in AGENTS.md.

- The tests, like `muon`, run from `build/<preset>/bin`, and the build tree is laid out like
  an install: `../lib/libmuon.so.0` and `../lib/muon/plugins/*.so`. `registry_test` and
  `panel_test` make their `Catalog` of that directory alone, so a build comes before `ctest`
  (the `builtins` target is their dependency). The tests of one item link its `<type>widget`
  library and load no module. `tests/oldiid.cpp` builds a module of an older interface into
  `lib/muon/refused`, which only `registry_test` reads.

- `muon --render out.png [--palette file.ini]` draws the default layout
  offscreen, through the built-in modules, with canned data: a fixed time
  (2026-11-13 09:41), the shipped fonts, a 1600x900 screen, scale 1,
  foreign slots as empty wells, World View drawn from a canned 3x3 world with
  the screen on the middle page. `tests/golden/panel.png` is compared exactly,
  as is `bottom.png`, a shelf of two rows along the bottom that `panel_test`
  draws the same way (`--render` reads no config); redraw them when a change is
  meant to change the picture.
- `muon --render-sheet out.png` draws every painter and the ramp.
- `muon --only <widget>` runs one widget as a plain window, as tall as it
  asks.
- `muon --trace-x` logs X events, task repaints and World View's held and changed worlds
  with their times.
- `fvwm-rig` (in `~/.fvwm/bin`) runs fvwm3 on Xvfb, for anything that needs a
  window manager: struts, embedding, page-switch timing. Notes:
  - Rigs from several worktrees at once need a `FVWM_RIG_DIR` each, under
    the worktree (not `/tmp`, which is noexec), and an install of the
    release build in `$FVWM_RIG_DIR/home/.local` (`cmake --install build/release --prefix
    $FVWM_RIG_DIR/home/.local`): the binary wants `lib/libmuon.so.0` and `lib/muon/plugins`
    beside `bin`.
  - Start muon with `fvwm-rig cmd "Exec exec muon"`: `FVWM_IS_FVWM3` is
    only set for fvwm's children, and `fvwm-rig exec` leaves none of them.
    `config` starts one at `up`, before the install; `fvwm-rig exec pkill -x
    muon` first.
  - `xterm` dies on a `chown` of its pty there; `xclock`, `xeyes` and
    `xmessage` (which takes focus) serve as clients. `xdotool` clicks the
    shelf.
- labwc runs without a screen, for anything Wayland: `WLR_BACKENDS=headless WLR_RENDERER=pixman
  WLR_LIBINPUT_NO_DEVICES=1 WLR_HEADLESS_OUTPUTS=2 labwc -C <config dir>`, in an `XDG_RUNTIME_DIR`
  of its own, which also gives muon a lock and a socket of its own.
  - `grim` takes the picture. Input comes from a client of `zwlr_virtual_pointer_manager_v1`, and
    outputs are scaled and turned off through `zwlr_output_manager_v1`; both are a page of C.
  - The action `VirtualOutputRemove` unplugs an output, which turning one off does not amount to.
  - `layerdock_test` starts one for itself, and is skipped where labwc is not installed.
- KWin runs without a screen in a container, for anything KDE: `kwin_wayland --virtual --width 1600
  --height 900 --no-lockscreen --socket <name>` under `dbus-run-session`, from Fedora's `kwin`.
  - It wants a render device: `--runtime nvidia --gpus device=1` with
    `NVIDIA_DRIVER_CAPABILITIES=graphics,utility,display`. Take the capability off the binary with
    `setcap -r`, or docker does not start it. `--output-count 2` gives a second output.
  - Input comes from KWayland's `FakeInput` and pictures from the D-Bus method
    `org.kde.KWin.ScreenShot2.CaptureWorkspace`, let through by
    `KWIN_SCREENSHOT_NO_PERMISSION_CHECKS=1`. grim has nothing to ask there.
  - The tray wants `kded6` running, from `plasma-workspace`, for the watcher. `KStatusNotifierItem`
    makes an item in a few lines.
  - Send a run's input from one process: each brings a pointer of its own, and a click in its first
    moment is lost. Give each run its own `XDG_CONFIG_HOME`, since KWin saves its desktop there.
- Qt Test for pure logic: layout, palette derivation and files, export
  substitution, task ordering and overflow, `_NET_WM_ICON` decoding, icon
  names from `.desktop` files, formats.
- The offscreen tests run with `QT_QPA_PLATFORMTHEME` empty. On 2026-11-28, after qtbase
  6.12.1 was rebuilt, `asktosave` under the desktop's `qt6ct` theme leaked KF6Notifications
  objects; with the theme empty it passes. Measured by running the test both ways.
- `coverart` runs with `tests/lsan.supp`, which suppresses `libcrypto.so`: Qt loads OpenSSL for
  `QNetworkAccessManager`, and LeakSanitizer reports 612 bytes it allocated. Every assertion
  passed before and after.
- A hidden `Panel` gets no resize event from `resize()`: Qt holds it until the panel is shown,
  and the panel places its `Lineup` beside the ridge in `resizeEvent` and `place`. So a test that
  sizes the panel with `resize()` shows it first. Seen in `panel_test` and `settingswindow_test`:
  the cut-off tests failed with the panel hidden and passed shown, offscreen. `Shelves::load`
  gives a panel its place and full length again, so a test that has resized one arranges it with
  `Panel::arrange`.
