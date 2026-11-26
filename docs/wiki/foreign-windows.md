# Foreign windows

Windows of other programs (the pager if asked for, the tray, later dockapps) go through
`ForeignSlot`, over `QWindow::fromWinId` and `createWindowContainer`.

## Taking a window

A slot takes a window id, or the next client to appear with a given
`WM_CLASS` instance. "Next" rather than "any listed" is how jian picks the
window of a program it just launched, and leaves another program's tray or a
pager from an earlier run alone. The slot selects `StructureNotify` on the
window and lets go on `DestroyNotify` or a reparent elsewhere.

## Save set

The slot adds the window to jian's save set with XFixes `ChangeSaveSet`,
target root. When jian dies the server moves the window to the root and maps
it. The core save set would move it to the nearest ancestor jian did not
create, fvwm's frame of the shelf, and in `fvwm-rig` fvwm destroyed that
frame and the tray with it.

## Pop-out

Qt reparents an embedded window along with its widget to the new top-level,
so a slot keeps its window. Verified in `fvwm-rig`: the pager and the tray
kept the same window and process both ways; the tray took a new icon while
out, the pager changed page from its window.

A foreign window sits above anything Qt paints, so edit mode's overlay could not cover
one: each slot hid its window and drew a Composite capture in its place. Edit mode is gone
(decisions.md, 2026-11-25) and the freeze, the capture and the Composite redirection of
the held window went with it. `git show c16f230` has the code, should drawers want it.

## World View (FvwmPager)

World View draws itself by default (drawing.md). FvwmPager is the `Pager`
setting, `worldview/pager`, off by default: the slot and the module exist
only while it is on, and with it off no pager process starts. Switching it
in the settings window starts or kills the module and gives the pane back or
takes it (verified in `fvwm-rig`: `pgrep FvwmPager` showed one on, none off;
a start with either value in `config.ini` did the same). The settings below
(Desks, Desk height) show only with it on.

- Offered when `FVWM_IS_FVWM3` is set and `FvwmCommand` is on the path. The
  drawn view needs the same for pressing a cell (`GotoPage`, sent as
  below); it reads its pages and windows from the root properties.
  `FVWMMFL_SOCKET` is no test: FvwmMFL hands it over only after
  `StartFunction`.
- Alias `JianWorldView`. Commands go over `FvwmCommand -c` as one batch per
  process, one process at a time, so fvwm runs them in order (FvwmMFL ran all
  forty lines of a single write). A launch: `KillModule`,
  `DestroyModuleConfig JianWorldView:*`, the module config, four colorsets,
  `Module FvwmPager JianWorldView 0 1`, or `… *` for the current desk alone.
- FvwmPager lays out its grid at start, so each new size or setting, held
  for 50 ms, starts a new pager. One launch in flight. A launch whose
  `FvwmCommand` failed or whose window did not come within 5 s is retried
  every half second, twenty times; a pager lost otherwise is restarted after
  half a second. Three fvwm `Restart`s each got it back first try.
- Colorsets 300 to 303: `Colorset` tone -4 on -2, `HilightColorset` ink on
  0, `WindowColorset` -6 on -1, `FocusColorset` -6 on +2. Resent when the
  palette settles; a running pager redraws. The only palette data sent to
  fvwm unasked.
- Labels use the widget's font as `xft:Family:pixelsize=N:weight=W`, N in
  the screen's pixels; the label bar is the font's height plus 2 (a 17 px
  font gave 19 px labels).
- **To check**: that a pager started with `*` follows desk changes at its
  geometry; that labels in tone -4 read on -2, else -5.

## Tray (stalonetray)

```
stalonetray --config /dev/null --parent-bg --geometry Nx1 --max-geometry Nx0 \
    --icon-size 22 --slot-size 26 --kludges force_icons_size --skip-taskbar
```

- N is how many 26 px slots fit across. `--config /dev/null` keeps
  `~/.stalonetrayrc` out; every rc option has a flag (1.5.0).
- stalonetray places itself in root coordinates whenever it resizes, as if
  top-level, which took it out of the shelf on every new icon. The slot moves
  it back after each `ConfigureNotify` and leaves the size alone.
- `--parent-bg`: once embedded, and when the palette settles, jian sets its
  own parent window's background pixel to tone 0 and clears the tray's window
  with exposures; icons redraw in place, nothing restarts.
- It outlives jian: started detached in its own session, it comes out through
  the save set. jian marks the window with `_JIAN_TRAY_ARGUMENTS` (the
  command line, newline-joined), and a new jian takes back a marked tray,
  keeping it if the arguments still fit.
- N is decided once the widget is laid out and shown, not on the first
  resize. A widget made while the panel is up (a config reload that
  rearranges, New Item) is resized to Qt's 100 px, which is 3 columns,
  before the panel gives it its slot. Deciding on that resize started
  `stalonetray --geometry 3x1` (`jian.tray` log, `fvwm-rig`, rewriting
  `spacing` in `config.toml` of a running panel); the same at the real
  width now starts 6x1 only. Resizes, a show, an embed and an exit
  restart one zero-interval timer, whose shot decides if the widget is
  visible. A Tray gone before the shot starts nothing. A popped-out tray
  decided at the window's width (6x1 in the rig).
- Replaced when N changes: the new one starts once the old window is gone, so
  the selection is free. Stopped with `WM_DELETE_WINDOW`, which hands icons
  back; `KillClient` killed a GTK `StatusIcon`'s program with an X error.
- Height: icons counted with `QueryTree` and one batch of `GetGeometry`
  (one child per icon plus two 1x1 windows of its own).
- Log: category `jian.tray`, info and up without a filter rule, on jian's
  stderr. `main` stamps every line with the time (`QT_MESSAGE_PATTERN`
  overrides), to be matched against `ps -o lstart`. One line each for: took
  back a tray (window, `--geometry`), started stalonetray (pid, `--geometry`),
  embedded a window, asked a tray to close, a tray gone (as asked, or a
  warning if not). Nothing per resize.
- A native XEmbed host stays rejected, for the reason in the Python
  `photon_tray.py`.
