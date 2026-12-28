# Foreign windows

Windows of other programs (the pager if asked for, the tray, later dockapps) go through
`ForeignSlot`, over `QWindow::fromWinId` and `createWindowContainer`.

## Taking a window

A slot takes a window id, or the next client to appear with a given
`WM_CLASS` instance. "Next" rather than "any listed" is how muon picks the
window of a program it just launched, and leaves another program's tray or a
pager from an earlier run alone. The slot selects `StructureNotify` on the
window and lets go on `DestroyNotify` or a reparent elsewhere.

## Save set

The slot adds the window to muon's save set with XFixes `ChangeSaveSet`,
target root. When muon dies the server moves the window to the root and maps
it. The core save set would move it to the nearest ancestor muon did not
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
- Alias `MuonWorldView`. Commands go over `FvwmCommand -c` as one batch per
  process, one process at a time, so fvwm runs them in order (FvwmMFL ran all
  forty lines of a single write). A launch: `KillModule`,
  `DestroyModuleConfig MuonWorldView:*`, the module config, four colorsets,
  `Module FvwmPager MuonWorldView 0 1`, or `… *` for the current desk alone.
- FvwmPager lays out its grid at start, so each new size or setting, held
  for 50 ms, starts a new pager. One launch in flight. A launch whose
  `FvwmCommand` failed or whose window did not come within 5 s is retried
  every half second, twenty times; a pager lost otherwise is restarted after
  half a second. Three fvwm `Restart`s each got it back first try.
- Colorsets 300 to 303 take World View's colors: `Colorset` lattice on desk
  (the separators, desk borders and labels share the foreground),
  `HilightColorset` ink on current desk, `WindowColorset` and
  `FocusColorset` the border on the body of an unfocused and a focused
  window. A mini window is a border and a fill, so the rim and title row are
  lost, and the current page has no outline. Resent when the palette
  settles; a running pager redraws. The only palette data sent to fvwm
  unasked. Compared in the rig against World View's own drawing.
- Labels use the widget's font as `xft:Family:pixelsize=N:weight=W`, N in
  the screen's pixels; the label bar is the font's height plus 2 (a 17 px
  font gave 19 px labels).
- **To check**: that a pager started with `*` follows desk changes at its
  geometry.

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
- `--parent-bg`: once embedded, and when the palette settles, muon sets its
  own parent window's background pixel to tone 0 and clears the tray's window
  with exposures; icons redraw in place, nothing restarts.
- It runs while its shelf is closed: `Panel::placeChildren` lays the items out
  past the screen's edge, where the panel's window clips them. Hidden instead,
  they left the tray of an earlier panel loose on the desktop, and a session
  begun with the shelf closed had none (2026-12-25, in the rig).
- The pointer going onto it is a leave to Qt, and going from it off the shelf is nothing at all
  (logged in the rig, 2026-12-28). So an auto-shown shelf asks where the pointer is every 250 ms
  from a leave until it goes back.
- It outlives muon: started detached in its own session, it comes out through
  the save set. muon marks the window with `_MUON_TRAY_ARGUMENTS` (the
  command line, newline-joined), and a new muon takes back a marked tray,
  keeping it if the arguments still fit.
- N is decided once the widget is laid out and shown, not on the first
  resize. A widget made while the panel is up (a config reload that
  rearranges, New Item) is resized to Qt's 100 px, which is 3 columns,
  before the panel gives it its slot. Deciding on that resize started
  `stalonetray --geometry 3x1` (`muon.tray` log, `fvwm-rig`, rewriting
  `spacing` in `config.toml` of a running panel); the same at the real
  width now starts 6x1 only. Resizes, a show, an embed and an exit
  restart one zero-interval timer, whose shot decides if the widget is
  visible. A Tray gone before the shot starts nothing. A popped-out tray
  decided at the window's width (6x1 in the rig).
- A tray without the mark is told by its command line. The mark is written
  on embedding, so a panel that dies between starting a tray and embedding
  it leaves one without, which the next panel took for someone else's and
  left holding the selection. `adopt()` asks X-Resource
  (`ResQueryClientIds`, `LOCAL_CLIENT_PID`, one request per stalonetray
  window, sent with the mark's) which process owns each unmarked window,
  reads `/proc/<pid>/cmdline` and takes the window if it is `stalonetray`
  with the arguments of `trayArguments` and no others, whatever the columns
  and sizes (`isMuonTray`: a number an argument starts with is ignored).
  Another program's, with another `--config`, rows or none, is left alone.
  A marked one comes first; of several the first is taken, the rest left.
  Taken back, it is marked and replaced if its columns are wrong, as any.
  Without X-Resource only marked ones are taken.
- Replaced when N changes: the new one starts once the old window is gone, so
  the selection is free. Stopped with `WM_DELETE_WINDOW`, which hands icons
  back; `KillClient` killed a GTK `StatusIcon`'s program with an X error.
- Height: icons counted with `QueryTree` and one batch of `GetGeometry`
  (one child per icon plus two 1x1 windows of its own).
- Log: category `muon.tray`, info and up without a filter rule, on muon's
  stderr. `main` stamps every line with the time (`QT_MESSAGE_PATTERN`
  overrides), to be matched against `ps -o lstart`. One line each for: took
  back a tray (window, `--geometry`; an unmarked one says so first), started stalonetray (pid, `--geometry`),
  embedded a window, asked a tray to close, a tray gone (as asked, or a
  warning if not). Nothing per resize.
- A native XEmbed host stays rejected, for the reason in the Python
  `photon_tray.py`.

Verified in `fvwm-rig` (Xvfb, which answered `ResQueryClientIds` with no
`ResQueryVersion` first): muon killed with SIGKILL as its log said it started
a tray left one unmarked, and the next muon logged that it had muon's
arguments and no mark and embedded it; a `3x1` started by hand with muon's
arguments was taken back and replaced by a `6x1`, one stalonetray left; one
with `--geometry 2x1` was left alone, muon starting its own beside it.

**To check**: X-Resource's version on the live Xorg; the pid when muon and
the server are in different pid namespaces (a flatpak, say), where `/proc`
could name another process, which only passes if it has muon's arguments;
the user's own sequence (Quit, relaunch, a `3x1` started 2 s before the new
muon), reproduced here only by rewriting `config.toml` of a running panel;
Dock from a popped-out tray's menu, only the reload's re-dock was run.
