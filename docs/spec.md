# Shelf rewrite: spec

Status: built through milestone 8; jian replaced the Python shelf on
2026-11-16. Items marked **OPEN** need a decision; items marked **VERIFY** are
claims to test before relying on them.

## 1. Goals

1. A panel that is an application in its own right: it owns its configuration,
   its palette and its settings GUI, and runs without fvwm.
2. Code a person can read top to bottom. C++20, Qt 6 Widgets, xcb. No
   generators, no templating engine, no environment variables as a data
   channel.
3. Palettes are suggestions. Generation proposes, the user edits, and every
   color on screen traces back to one line in one file.
4. Widgets are self-contained units that can be rearranged, removed and
   popped out at runtime.
5. Parity or better for the widgets being ported. No new widgets in this
   round.

Non-goals for this round: the dockapp tray, a new system monitor, notes,
pomodoro, calendar, the Winamp-style player skin and analyzer. Section 12
records them so the architecture leaves room, and nothing more.

## 2. Scope

| current piece                                                                          | fate                                                                                                           |
| -------------------------------------------------------------------------------------- | -------------------------------------------------------------------------------------------------------------- |
| `shelf-panel` frame, layout, resize, side switch                                       | ported, layout model replaced (section 4)                                                                      |
| keys for side, width and hiding (`--toggle-side`, `--adjust-width`, `--toggle-hidden`) | dropped: the panel's menu docks it, dragging resizes it; a compact mode may replace hiding later               |
| clock                                                                                  | ported                                                                                                         |
| World View (FvwmPager swallow)                                                         | ported as an fvwm-only widget (section 7.2)                                                                    |
| tasks                                                                                  | ported, pinned grid and overflow redesigned (section 7.3)                                                      |
| media                                                                                  | ported, plus trackbar and source selector (section 7.4); volume and output a widget of their own (section 7.5) |
| tray (stalonetray swallow)                                                             | ported (section 7.6)                                                                                           |
| meters                                                                                 | dropped                                                                                                        |
| launcher rows (`item` lines, all commented out today)                                  | dropped for now                                                                                                |
| group headers and collapsing                                                           | removed, replaced by edit mode (section 5)                                                                     |
| `bin/palette`, `palette/templates/`, `roles.j2`, wallust                               | replaced by the palette model, editor, in-process extraction and exports (sections 8, 9)                       |
| `lib/Thumbnail` as the tasks thumbnail source                                          | replaced by capture in the panel (section 7.3)                                                                 |
| `photon_palette.py` reading `colorsets`                                                | removed; the panel never reads fvwm files                                                                      |
| `shelf-snapshot`, `palette sweep`                                                      | replaced by an offscreen render mode and the editor's candidate view                                           |

## 3. Architecture

One process. Built-in widgets are `QWidget` subclasses living in it, sharing
one palette object, one set of painters and one X connection. This is what
makes pop-out cheap: a popped-out widget is the same object reparented to a
top-level window, with no second process and no IPC.

Windows that belong to other programs (the pager, the tray, later dockapps)
go through one class, `ForeignSlot`, which wraps `QWindow::fromWinId` and
`createWindowContainer` and handles finding the window, reparenting it,
resizing it and noticing when it dies. The current code does this twice,
separately, in `photon_pager.py` and `photon_tray.py`.

A slot is handed a window id, or told to take the next client the window
model sees appear with a given `WM_CLASS` instance. The window model
announces each window that joins the client list, shown or not, once its
properties are read. Taking the next one rather than one already listed is
how the panel picks out the window of a program it has just launched, and
keeps it from taking another program's tray or a pager left from an earlier
run. Qt reparents the window into the panel's top-level window at the
slot's place. The slot selects `StructureNotify` on it and lets go on a
`DestroyNotify` or on a reparent to a window that is not the panel's.

The slot also puts the window in the panel's save set, through XFixes
`ChangeSaveSet` with the root as target, so that when the panel dies, however
it dies, the server moves the window to the root and maps it, and the window
manager takes it as a window of its own. The core save set moves it to the
nearest ancestor the panel did not create, which is the window manager's
frame of the panel; in `fvwm-rig` fvwm destroyed that frame, and the tray's
window with it. The pager comes out too, until the next panel's `KillModule`
ends it.

stalonetray places itself in root coordinates each time it resizes, as if it
were still top-level; in `fvwm-rig` that took it out of the panel whenever an
icon arrived. So the slot moves the window back to its place after every
`ConfigureNotify`. It leaves the size alone.

### 3.1 Source layout

Its own repository, `~/projects/jian`. The program is `jian`.

```
src/
  main.cpp            argument parsing, single-instance check, startup
  panel/              Panel window, slot layout, edit mode, pop-out, struts
  palette/            Palette model, ramp, file I/O, extraction, export
  paint/              the bevel painters from photon.py, themed icons
  x11/                xcb connection, atoms, event filter, WindowModel,
                      requests to the window manager
  media/              MPRIS, sink and cover art sources, free of widgets (section 12)
  widgets/            clock, tasks, media, sound, pager, tray, ForeignSlot
  settings/           the settings window and palette editor
exports/              the export targets that come with the program (section 9)
tests/                Qt Test, golden images
```

### 3.2 X connection

Use Qt's own xcb connection (`QNativeInterface::QX11Application`) and receive
events through one `QAbstractNativeEventFilter`. No second connection and no
`QSocketNotifier`. Qt already selects events on the root window and event
masks are per client, so the filter must OR its bits into the existing mask
rather than replace it.

Verified in `fvwm-rig` (Qt 6.11.3): bits OR-ed into Qt's root mask (enter,
leave, `StructureNotify`, `PropertyChange`) bring their events to the
filter, but `SubstructureNotify` on the root cannot follow frames. Qt drops
a `ConfigureNotify` when a later one with the same `event` window is
queued, and for a substructure event that window is the root, so a page
switch moving ten frames delivered one or two of them: 8 of 43 over four
switches. Qt also re-reads the RandR screens for every `ConfigureNotify`
whose `event` is the root. Turning off `Qt::AA_CompressHighFrequencyEvents`
brought all 43 through, at the cost of uncompressed pointer motion for the
whole program. So the window model follows each client through
`StructureNotify` on the client itself (section 6), and the root needs only
`PropertyChange`.

### 3.3 The widget contract

```cpp
class ShelfWidget : public QWidget {
public:
    virtual QString id() const = 0;                // stable, used in config
    int heightForWidth(int w) const override = 0;  // natural height
    virtual int minimumHeightForWidth(int w) const;
    virtual bool wantsSpare() const;               // takes leftover height
    virtual void paletteChanged();                 // repaints
    virtual void paletteSettled();                 // passes colors on
    virtual QWidget* settingsPage();               // nullptr if none; caller owns it
    void setLight(Qt::Edge light);                 // side lit from; the panel sets it
signals:
    void heightChanged();
};
```

`paletteSettled()` is how the pager and the tray hand new colors to the
programs that draw them (7.2, 7.6). The panel calls it once the palette has
held still for 300 ms, so that dragging a color in the editor repaints the
panel at every step but sends another program only the color it stops on.

A settings page changes its widget through the widget's own setters, so a
change shows at once, and the widget signals it so that `config.ini` is
written, as the media widget's source selector already did.

Text is drawn in the family of the desktop's font (qt6ct's `general`, Linux
Libertine here) at 10 points, whatever size the desktop sets, as `photon.py`
drew it. Its weight is regular, or semibold where section 5 says, and not
the desktop's. The clock alone takes the desktop's fixed-pitch font, at a
size it works out from its width.

A widget owns nothing outside its own rectangle, and does not know whether it
is docked or popped out. The existing rule carries over: a widget does not
talk to fvwm. The one exception is the pager, which is an fvwm module by
definition and keeps all fvwm traffic inside its own file.

### 3.4 Configuration

`~/.config/jian/`:

```
config.ini          side, width, spacing, widget order, pop-outs, per-widget settings
palette.ini         the live palette (section 8)
palettes/           named presets, same format
history/            timestamped copies of palette.ini, written on each save
exports/            export targets (section 9)
```

Every file is written by the GUI and editable by hand. A file changed on
disk is picked up through `QFileSystemWatcher`. `.panel.state` and
`panel.items` merge into `config.ini`.

**OPEN**: INI through `QSettings` (no dependency, but the GUI rewrites the
file and drops comments) or TOML through a vendored header (toml++). Draft
assumes INI.

## 4. Layout

The panel is an ordered list of slots, one widget per slot. Unless
`config.ini` says otherwise the order is clock, World View, tasks, media,
sound, tray; a widget that is not offered (7.2, 7.6) is left out. For a
given width:

1. Every widget gets its natural height.
2. Spare height goes to widgets with `wantsSpare()`, split evenly. Today that
   is tasks alone.
3. If the naturals exceed the panel, widgets shrink toward their minimum,
   those that want spare first.
4. If the minimums still exceed the panel, the bottom slots are clipped and
   edit mode flags them. The panel does not scroll.

The `flex` directive and the pinned-to-bottom rule disappear: slots above a
spare-taking widget sit at the top, slots below it sit at the bottom, as a
consequence of step 2.

The panel's context menu holds Edit widgets, Dock left or right,
Settings… and Quit, which ends the panel (issue #12). With unsaved palette
changes, Quit first asks to save them, as closing the settings window does;
Cancel keeps the panel running. Popped-out widgets do not hold it up.

Width stays resizable by dragging the inner edge. The panel types its window
`_NET_WM_WINDOW_TYPE_DOCK` and sets the strut on it as
`_NET_WM_STRUT_PARTIAL` and `_NET_WM_STRUT`.

Verified in `fvwm-rig` (fvwm3 1.1.5, 1600x900, `EwmhBaseStruts 0 0 0 0`):
fvwm3 honors the strut and follows it live. A window maximized after each
change spanned x 0 to 1439 with the panel 160 wide, 0 to 1359 after dragging
it to 240, 0 to 1399 after editing `config.ini` to 200, and 200 to 1599
after moving it to the left. A window maximized before a change keeps its
size until it is maximized again, as with `EwmhBaseStruts`. fvwm3 leaves
`_NET_WORKAREA` at the full screen throughout. So `EwmhBaseStruts`,
`--print-struts` and `--adjust-width` leave `config`, and `config.ini` needs
no strut command.

fvwm makes a dock sticky but still gives it a title, and `config` sets
`Style * NoDecorHint`, which ignores the frameless hint Qt sets. `config`
therefore keeps a `Style jian !Title, !Handles, BorderWidth 0, Layer 5,
EWMHIgnoreStackingOrderHints` line in place of the `ShelfPanel` one. fvwm puts
a dock in layer 6, with the dialogs and picture-in-picture windows `config`
raises there. `Layer 5`, where the Python shelf sat, keeps it under them;
verified in `fvwm-rig`, it takes only with the stacking hints ignored.

## 5. Widget separation, visual rules and edit mode

Headers go. A widget is drawn straight on the panel's face, and nothing
frames it. Between two docked widgets the panel draws one rule from the
screen edge to the frame: three rows, tone -4, then -3, then +2, flush with
the face, with `spacing` pixels of face above and below it. The panel leaves
the same spacing at its top and bottom; there is no rule above the first
widget or below the last. `spacing` is a setting in `[panel]`, 0 to 20
pixels, 10 by default. Tasks take none: their rows and pinned strip run to
the rule, and to the panel's end when tasks come first or last. Held off the
rule, a strip at the bottom of the list floated, and the room is better
spent on rows. Chosen over 4 pixels, and over no rule beside tasks, rendered
side by side. The rule is lit from above, so it does not change with the
panel's side. `tests/golden/panel.png` shows it.

Tiles (each widget on a raised tile on a ground of tone -2) and grooves (no
edge, the five-row `groove` between slots) were built beside bays in
milestone 6 to compare, and bays were chosen: each widget sunk into the face
behind a one-pixel soft bevel, 2 pixels from the panel's edges. Bays gave
way to full-width widgets with etched edges because, with the wells inside
them, the edges inverted the hierarchy: a task row was framed more strongly
than a widget. The etched edges, a rule along the top and the bottom of each
slot with a separator between them (flat, a channel or a ridge, as set),
gave way in turn: each boundary drew four dark lines in about eleven pixels,
more ink than anything it parted. One rule, space alone, and a lower ground
for the widgets that are only read were mocked up side by side, and the one
rule was chosen. `separator` and `separatorHeight` are no longer read, and a
`config.ini` that has them loses them at its next save.

The rule grew from two rows to three, and the task rows lost the crack
between them: a crack between rows drew more ink than the rule between
widgets, which inverted the hierarchy again. Chosen from four variants
rendered side by side.

Every widget keeps these rules, and later ones should too:

- **Inset.** Content stands 6 pixels in from the screen edge and from the
  frame: wells, buttons, text, the tray's icons. What runs the full width,
  the rule, the task rows and the pinned strip, keeps its content to the
  same inset. Text that follows an icon starts at 28 pixels, after the
  icon's 6, 16 and 6. A widget keeps no room of its own above or below its
  content: `spacing` is that room.
- **Three edges.** Raised is something to press: a button, a task row or
  tile, the slider's thumb. Sunk holds content or a value: World View, the
  cover, a thumbnail, the trackbar, the volume groove. The rule parts
  widgets. Nothing else draws an edge.
- **Brightness follows importance.** The focused task is the brightest face
  on the panel. There are no white fields: a field is for typing and the
  panel has nothing to type into, so text sits on the face. A button's face
  runs from a top tone to a bottom tone that the palette holds, both +1 by
  default: a gradient from +3 to -3 under the text made it harder to read.
  The slider's thumb is drawn as a button.
- **Weight.** Text is regular whatever the desktop's weight; the focused
  task and the time are semibold.
- **Empty room is face.** Room a widget leaves unused is plain face, with no
  floor and no edge. The room under the tasks stays there, for the widgets
  of section 12.

Every bevel is lit from above and from the desktop, which the panel faces: a
panel docked left is lit from the upper right, one docked right from the
upper left. Horizontal edges look the same either way. On vertical ones the
lit and the shaded edge change places, and an etched line's light half moves
to the other side of its dark one; the frame was drawn so already. The panel
tells its widgets, docked or popped out, and the edit overlay where the light
comes from, and tells them again when it changes sides.

Edit mode is entered from the panel's context menu or the settings window.
While it is on:

- each slot shows an overlay with its name, a drag grip, a pop-out button and
  a remove button;
- dragging the grip reorders slots, with a line marking the insertion point;
- a strip at the bottom lists widgets not currently placed, to drag in;
- widget input is suspended, so a click on the pager does not change page.

Leaving edit mode writes `config.ini`. Collapse does not survive as a
separate feature: removing a widget is the same operation, and it comes back
from the strip.

The context menu reads "Edit widgets", and "Done editing" while edit mode is
on. The overlay is a layer over the slots that takes every press. Across the
top of each docked slot it puts a 20-pixel raised bar: a grip of the scale's
marks at the left, the widget's name, then pop-out and remove `button`s. The
rest of the slot is veiled with face at 60%, so the widget shows through
dimmed. The bar is what drags. While it does, a copy of the bar follows the
pointer and a 3-pixel line in the selection color marks the gap the slot
will go into: the gap before the first slot whose middle is below the
pointer. A drop outside the slots does nothing.

The strip is a sunken well under the slots holding a `button` for each
widget the catalog offers on this system (World View only with fvwm, the
tray only with stalonetray) that the order lacks, in the default order. A
click puts the widget last; a drag puts it at the line. The strip takes its
height from the slots, which are laid out above it, and is gone when there
is nothing left to add. Remove deletes the widget, so a pager or tray stops,
and adding one back makes it anew.

A slot that the layout runs past the bottom (section 4, step 4) gets its
bar in the selection color, its name followed by "(clipped)". Slots with no
room left for a bar are named in a band of the selection color along the
bottom: "No room: Tasks, Tray". Both are measured against the room above
the strip, as the column is drawn.

A foreign window sits above anything Qt paints in the panel, so the overlay
can neither cover nor intercept it. In edit mode the foreign slots freeze:
each hides its window and draws a picture of it in its place. The slot asks
for automatic Composite redirection of the window it embeds, so that the
picture comes whole from the window's own storage even though the context
menu covered it a moment before; without Composite the picture may show
what covered it. A window that arrives while frozen, such as a relaunched
pager or a re-added tray, stays hidden until edit mode ends. Verified in
`fvwm-rig`: two clicks on other pages of the frozen pager left fvwm on page
0 0 of desk 0, and the same click after edit mode moved it. A widget popped
out stays live in edit mode.

Pop-out reparents the widget to a normal top-level window with its own
`WM_CLASS` instance (`jian-media` and so on), so a window manager rule can
target it. Its position is remembered. Closing the window docks it back.

The class is `Jian`. fvwm matches `Style` names with case, so `config`'s
`Style jian` line for the panel, whose instance and class are both `jian`,
leaves the windows alone; with the class `jian` they lost their titles in
`fvwm-rig`. A window is as tall as its widget's natural height at its width,
which is the width the widget had in the panel.

`config.ini` keeps the state, and it survives a restart of the panel:

```ini
[panel]
format=1
widgets=clock, worldview, tasks, media, sound, tray
popped=media

[popout]
media=188, 420
```

A popped-out widget keeps its place in `widgets`, where it docks again.
`[popout]` holds where each window's frame was last, written once a move has
settled for half a second and when the window closes, and kept after the
widget docks for the next time it pops out. A widget with no place yet opens
beside the panel, level with its slot as far as the screen allows. Qt takes a
position as the frame's only when it is set before the window exists; a
window placed by its inside instead came up 11 pixels lower in `fvwm-rig`
than asked, on every restart. Widgets that `widgets` names but that cannot
run here (7.2, 7.6) keep their place in it too, so that a panel started
without fvwm does not drop World View from the file.

Every save writes `format=1`. A file without it comes from before sound was
a widget of its own (7.5), so loading it puts sound just after media, docked
even if media is popped out, unless `widgets` has sound already or lacks
media. Removing sound later saves the file with `format`, so it stays
removed.

Verified in `fvwm-rig`: the pager and the tray survive the reparent both
ways. Qt moves the window a slot holds to the new top-level window, which is
the panel's own, so the slot does not let go. Popped out from edit mode and
closed again, each kept the same window and process, the tray took a new
icon while out, and the pager changed page from its window. Neither needs a
relaunch; the pager is started again only when its size changes, as it is
anywhere. A popped-out window is an ordinary one, so it stays on its page
unless a window manager rule makes it sticky.

## 6. Window model

`x11/WindowModel` is the single source of truth about client windows, used by
tasks and available to anything later. It holds one record per client:
title, class, icon, state bits, desktop, and the client's geometry in root
coordinates. Records are filled once when a client appears and then changed
only by the event that reports the change. Property fetches that are needed
go out as a batch of xcb cookies and are collected together, so a pass over
a burst of events costs one round trip, and one more when windows appeared.

A page switch costs no round trips. fvwm moves every frame on the desk,
minimized ones included, before it sets `_NET_DESKTOP_VIEWPORT` (whose value
fvwm3 leaves empty), so the viewport is not read: a client is shown when its
geometry meets the screen. The geometry comes from the synthetic
`ConfigureNotify` that ICCCM 4.1.5 has a window manager send a client it
moves, which carries root coordinates. A real one, from a resize, has
coordinates within the frame and costs one batched `TranslateCoordinates`.
A focus change that comes with a switch costs one fetch of
`_NET_ACTIVE_WINDOW`. An update runs 5 ms after the first event of a burst;
a switch and its focus change span about 2 ms in `fvwm-rig`, so a switch
fires one signal.

Frames are not followed. Watching them (3.2) lost moves to Qt's compression
a second way: fvwm follows each frame move with a synthetic `ConfigureNotify`
on the frame, a workaround it keeps for Tk, and Qt kept that one and dropped
the real one, so 27 of 38 moves arrived. A client's own synthetic event is
the newest for its window, so compression only drops stale ones.

This targets the page-switch lag. The current `refresh()` makes about six
synchronous round trips per client across every page on each run. There is
also a specific path worth naming as a hypothesis, not a diagnosis: the
first time a frame is seen moving, `_on_configure` records it and returns
without scheduling a refresh, so if the viewport-triggered refresh ran before
that frame landed, the list stays stale until some unrelated event arrives.
That would explain lag that appears on first visits to a page and is hard to
reproduce afterward. `_on_configure` also tests the view against the frame's
position negated, so many moves into or out of view are not seen as changes.
Neither path exists here: there is no frame to discover, and visibility does
not wait for a refresh.

Requirement: the list is correct within one frame (16 ms) of the last
`ConfigureNotify` of a page switch. A `--trace-x` flag logs event arrival and
repaint times so the intermittent case can be caught when it happens.

Measured with `--trace-x` in `fvwm-rig`: twelve windows over five pages, ten
switches, the first five each a first visit to its page. Each switch moved
eleven windows within 0.5 ms, and the corrected list was painted 5.5 to 6.5
ms after the last `ConfigureNotify`, after one round trip, for
`_NET_ACTIVE_WINDOW`. First and later visits did not differ.

## 7. Widgets

### 7.1 Clock

The time at the left end, the date at the right, each from a QDateTime
format that `config.ini` holds as `[clock] time` and `date`. A newline in a
format starts another line on its side, written `\n` in the file, so a date
can stand over its weekday. Time lines align left, date lines right.

The width sets a size: 11 points at 200 pixels and in proportion. Each side
is drawn at its own percentage of that size, rounded to a whole point, which
`config.ini` holds as `[clock] timeSize` and `dateSize`, 100 unless set. Where
the widest time line and the widest date line do not fit side by side, the
size steps down a point at a time, so that both sides shrink together and
keep their proportion. Neither goes below 8 points: a side that reaches 8
stays there while the other shrinks on. Text too wide even then is cut short
with an ellipsis.

Each side stands 6 pixels in from its edge (5), and the time is semibold.
A side stands 30 pixels tall at 11 points and in proportion, and a line of
its own size taller for each line past its first. The strip is as tall as
the taller side, and each side is centred in it.

### 7.2 World View

FvwmPager in a `ForeignSlot`, under the module alias `JianWorldView`,
showing desks 0 and 1 stacked, or the current desk alone. The widget is
offered only under fvwm: `FVWM_IS_FVWM3` is set, as fvwm sets it for
everything it starts, and `FvwmCommand` is on the path. `FVWMMFL_SOCKET`
cannot be the test: FvwmMFL hands it to fvwm only after `StartFunction` has
run, so a panel started there never has it, and `FvwmCommand` finds the
socket without it.

The widget owns everything fvwm needs for it and sends it over `FvwmCommand
-c`, a batch to a process and one process at a time, so that fvwm runs the
commands in order; in `fvwm-rig` FvwmMFL ran every line of a single write,
forty lines included. A launch is `KillModule`, `DestroyModuleConfig
JianWorldView:*`, the module configuration, the four colorsets, then
`Module FvwmPager JianWorldView 0 1`, or `Module FvwmPager JianWorldView *`
for the current desk alone: FvwmPager takes an asterisk in place of the
first desk to mean that it always shows the current desk, even as the user
switches desks. The configuration is the old `*ShelfPager:` block less the
lines that set defaults: the colorsets, `Font`, `Rows 2` (`Rows 1` for the
current desk), `MiniIcons`, `SolidSeparators`, `HideSmallWindows`,
`UseSkipList` and `Geometry`. **VERIFY** in `fvwm-rig`: that a pager
started with `*` follows the desk as it changes, at the geometry it was
given.

Two settings choose what it shows. `config.ini` `[worldview]` `currentDesk`
(default false) shows the current desk alone instead of desks 0 and 1.
`deskHeight` makes each desk's page that percent of its width tall, 100 for
square desks; unset, as it is by default, the pages take the screen's
proportions. As a share of the width, the shape holds when the panel's
width changes. The labels keep their own height either way.

FvwmPager lays out its grid when it starts, so each new size of the slot or
change of settings, once it has held for 50 ms, starts a new pager. One
launch is in flight at a time, and a size or settings that changed meanwhile
are taken up when the window arrives. A pager lost any other way means fvwm
restarted or the module died, and the widget starts it again after half a
second. While fvwm restarts, `FvwmCommand` fails or its commands go nowhere,
so a launch whose `FvwmCommand` failed, or whose window has not come within
five seconds, is tried again every half second, twenty times. Three
`Restart`s in `fvwm-rig` each brought the pager back at the first try. The
widget kills the pager when it goes; when the panel is killed instead, the
pager's window dies with the panel's and FvwmPager exits.

The pager colorsets are fixed at 300 to 303, far above the numbers configs
give their own. They carry the colors colorsets 21, 20, 36 and 37 had,
through the table in 8.1:

| colorset | pager option      | fg      | bg      |
| -------- | ----------------- | ------- | ------- |
| 300      | `Colorset`        | tone -4 | tone -2 |
| 301      | `HilightColorset` | ink     | tone 0  |
| 302      | `WindowColorset`  | tone -6 | tone -1 |
| 303      | `FocusColorset`   | tone -6 | tone +2 |

`pager_desk` is not among them, as it was not among the old ones.
`Colorset` once had tone -6, which drew the darkest lines on the panel
around empty desks. **VERIFY**: FvwmPager draws the grid and the other
desks' labels in that one foreground; whether -4 leaves the labels readable
on -2 needs a look in `fvwm-rig`, and if not it is -5. A palette
change re-sends the four `Colorset` lines once the palette has held still
(3.3), and a running FvwmPager redraws from them. This is the only place palette data crosses to fvwm without the
user asking for an export.

The labels are in the widget's font, sent as an Xft name at its whole pixel
size (`xft:Family:pixelsize=N:weight=W`), so that the widget knows their
height: FvwmPager's label bar is the font's height plus 2. In `fvwm-rig` a
169x228 pager drew 19-pixel labels over 95-pixel desks for a 17-pixel font,
as computed. The natural height is a label and a page for each desk shown,
each page in the proportions of the screen's virtual geometry or as tall as
`deskHeight` makes it, and the pager fills a sunk well 6 pixels in from each
side (5), whose edge adds to that height.

Verified in `fvwm-rig` (fvwm3 1.1.5): module configuration sent at runtime
behaves as configuration read from `config` does. A pager started after
`*Alias:` lines sent with `FvwmCommand` used them. `$[...]` in such a line
is expanded when the line runs, alike for a line sent at runtime and one in
a file read with `Read`: a `Font $[infostore.bigfont]` line stored while
`bigfont` named a 24-point font, followed by a change to 8 points, gave
24-point labels both ways. So the note in `~/.fvwm/AGENTS.md` that such
lines do not expand `$[...]` does not hold for `$[infostore.*]`. The widget
sends no `$[...]`.

`config` keeps one line, so that the pager's window does not show as an
ordinary one for the moment before the slot takes it:

    Style JianWorldView !Title, !Handles, BorderWidth 0, HandleWidth 0, \
        Sticky, WindowListSkip, CirculateSkip, NeverFocus, !Iconifiable

Without it the window gets the styles that match its class, `FvwmPager`.

### 7.3 Tasks

Pinned (sticky) windows are a strip of tiles above the rows. The strip has
as many rows, a tile tall, as square tiles would need, as many across as
fit; the windows are spread evenly over them, earlier rows taking one more,
and a row's tiles share its width, so none is left at the right. A tile less
than twice as wide as tall is its window's icon and nothing else (issue #5),
three quarters of the tile's height and centred, as the Python shelf's 24 in
32, and its title is a tooltip. A wider tile shows the title instead: the
icon stands at its left, inset as from the top, and the title follows after
the same gap. Tiles are bigger than that shelf's 32 pixels by default, since
those were hard to hit (issue #10). The window model decodes the icon
nearest 128 pixels, so a tile scales it down rather than up whenever the
window offers one that large.

The strip and the rows run to the widget's edges, 4 pixels of face apart;
a rule is for parting widgets (5). Room they leave empty, under the last
row, is plain face. A row's icon stands at 6 pixels and its title at 28.

Two settings, `[tasks]` `pinnedAtBottom` and `minimizedAtBottom`, both
false by default, move things down. With the first the strip sits against
the widget's bottom edge, the 4 pixels above it, and the rows start at the
top. With the second the minimized windows keep their order but move down
until the last of them meets the bottom of the rows' room, so the room left
empty lies between them and the open windows. A list with no room to spare
stays as it is.

Each row is a slat, raised a little from the face: lit along its top in its
face's tone +3 and shaded along its bottom in the face's tone -3, held
within the ramp. The face is tone 0, -1 for a minimized window and +2 under
the pointer. Rows touch: one row's shaded bottom lies over the next row's lit
top. The icon and the title are centred in the row's height. Rows have no
edges at their sides: etched all round, as Photon 6.2.1's task buttons
are, they made the widget's edges busy.

A minimized window's thumbnail belongs to its row: the slat's face and
shading take in the title and, below it, the thumbnail in a sunk trough 6
pixels in from each side and from the slat's bottom. The last row's shading
is then what parts the list from the room under it.

A tile takes the same faces and is shaded the same way on all four sides,
lit on the side the light comes from (section 5). Tiles touch. A tile
without an icon shows its window's first letter in the icon's place. A
tile's title is set as a row's: elided, centred in the height, and in dim
ink when the window is minimized.

The focused row or tile is pressed in: its face is tone +2, as under the
pointer, and its shading is reversed, shaded along the top and lit along the
bottom, with no outline, and its title is semibold. At +4 it glared.

The panel captures thumbnails itself through the Composite extension
(`xcb_composite_name_window_pixmap`), scaled down and held in memory. This
replaces `lib/Thumbnail` and the `images/thumbs/` directory for the panel's
purposes.

- A mapped window is recaptured when it loses focus.
- An unmapped window has no pixmap, so a minimized window shows its last
  capture from before it was minimized. A window is unmapped before the
  focus leaves it, so the panel names the focused window's storage while it
  has the focus and reads it when the focus moves; named storage outlives
  the unmap.
- The panel redirects each listed client itself, automatically, whether or
  not a compositor runs, rather than the root's subwindows. A capture then
  shows the client without its frame, and the panel's own windows and every
  popup stay unredirected. Under `xcompmgr` the client's storage nests in
  its frame's at the cost of one more copy per redraw.
- No Composite extension: icons only.

Verified in `fvwm-rig` (Xvfb, no compositor): automatic redirection of each
client gives storage that `NameWindowPixmap` and `GetImage` read correctly,
and costs nothing visible. A screenshot of four windows before and after
they were redirected differed in no pixel, and page switches with two
windows redrawing all the time still painted the list 5.8 to 7.1 ms after
the last `ConfigureNotify`.

Tried under `xcompmgr` in `fvwm-rig`, both as the live session runs it,
`xcompmgr -o -Cc`, and as `xcompmgr -c -C`. The live command is not what it
reads as: `-o` takes a value, so `-Cc` becomes the shadow opacity and
neither `-C` nor `-c` applies. A window minimized while the compositor ran
showed its capture, and ten screenshots over two seconds under `-c -C`
differed only in the second hand of an `xclock`. Nothing flickered or went
black, and the pager and the tray drew as without a compositor.

A capture is a `GetGeometry` and a `GetImage` round trip and a scale to at
most 400x400, taken one per turn of the event loop. A 1250x868 window took
1.4 to 4.6 ms in a release build (4.7 to 7.2 ms under ASan), a 300x200 one
about 0.3 ms. Not measured: a 4K window, with seven times those pixels. If
that blocks visibly, the next step is to scale on the server with RENDER
and read only the small image.

Overflow, in order, as the list outgrows its height:

1. minimized-window thumbnails shrink together to a floor height;
2. below the floor they collapse to plain rows, oldest first;
3. the row list scrolls.

The strip keeps its size when room runs short; only the rows give way.
Rows never go below `ROW_H`. The tile, the thumbnail height and the floor
are settings, `config.ini` `[tasks]` `tile` (default 48), `thumbnail`
(default 136) and `floor` (default 64), all in pixels. A thumbnail takes its
height when there is room, and a floor above it acts as the height. "Oldest"
is the window minimized longest ago.

### 7.4 Media

Ported: MPRIS transport, marquee title, cover art. The Python widget's sink
volume and output selection are the sound widget (7.5). Its
picture-in-picture monitor, which held a browser's floating video in the
well, is dropped: at the panel's width the video was too small to be of use.

Added:

- **Trackbar.** Position, length, click and drag to seek. MPRIS does not
  signal position, so the bar advances from a local timer between `Seeked`
  signals and playback-state changes, and only while playing and visible.
  Hidden for players that report `CanSeek` false or no length. The position
  is read again when the state, the rate or the track changes, any of which
  can move it without a `Seeked`, and the timer fires when the time shown
  under the bar next turns over a second at the player's rate; the bar's
  chunks move less often than that. A drag shows where it will land and
  seeks on release, by `SetPosition` with the track's id, or by `Seek` over
  the distance for a player that gives no id.
- **Source selector.** "Automatic" follows the most recently playing player:
  of those playing, the one that started last; with none playing, the one
  that started last; else the first the bus lists. The Python widget kept a
  playing player until it stopped instead. Pinned, the controls keep to one
  player by its well-known name less any `.instance…` suffix, `vlc` for
  `org.mpris.MediaPlayer2.vlc.instance4242`, kept in `config.ini` `[media]
source`. A unique bus name lasts one run of the player, and the suffix of
  a player that can run twice carries its pid. The choice is the widget's
  context menu: "Automatic", then each player the bus lists by name, the
  one in use checked. A right-click anywhere on the widget opens it, docked
  or popped out.

Top to bottom, 6 pixels in from each side (5): the title, the subtitle, the
cover in a well shaped to it, transport, the trackbar, and the times, 6
pixels apart but for none between the title and the subtitle and 2
between the trackbar and the times. The title and the subtitle are each
centred while they fit and scroll on their own while they do not. Each is
a format, `config.ini` `[media] title` and `subtitle`, `%title%` and
`%artist%` unless set, in which `%field%` stands for the track's value:
`title` (the file name for a track without one), `artist`, `album`,
`albumartist`, `track`, `disc`, `year` (of `xesam:contentCreated`),
`genre`, `composer`, `length` (as the times show it) and `filename`, lists
joined with commas. A field the track lacks gives nothing; a `%word%` that
names no field, or a lone `%`, stays as written. `<b>` and `</b>` turn bold
on and off, `<i>` and `</i>` italic, each on its own and to the end of the
line if left open; any other `<…>` is text. Only the format is read for
them, so a value is drawn as written. An empty format takes no row, and
with both empty the gap under the lines goes too. A format that gives
nothing keeps its row, so the height does not follow the metadata.
Each line has a size of its own, `[media] titleSize` and `subtitleSize`, in
points (default 10), and its row grows with it: 16 pixels at 10 points and
in proportion. With no track the title, where it has a row, is "—" and the
subtitle empty, whatever the formats. The times are the time played at the
left and the track's length at the right, m:ss, or h:mm:ss from an hour on;
they show with the trackbar or not at all. The transport buttons' height
is a setting, `config.ini` `[media]` `buttonHeight` (default 22), in
pixels; their marks scale with them, 7 pixels tall at 22, centred. The
lines are text on the face, with no field around them. The source was a
drop-down over the cover until it moved to the context menu: it is set
once and seldom changed, and the cover and the title already say which
player is in use.

The trackbar is a progress bar as Qt's Windows style draws one, whatever
style the desktop uses, with chunks 5 pixels wide rather than 7, in
palette colors: chunks in fill, a frame sunken in tones -4 and +4, not
Qt's palette, which follows these only through the qt6ct export (9). At 16
pixels tall its chunks are 10 tall. A full bar ends in part of a chunk, as
it did in Windows. Its frame is lit from the top left on
either side of the screen.

`mpris:artUrl` is whatever the page a browser plays put there, so cover art
is bounded: a fetch is abandoned past 8 MB or ten seconds, or when the track
changes, follows at most three redirects and only to http or https, and a
local cover must be a regular file within the same 8 MB, read directly
rather than through Qt's network layer. Loopback and private addresses are
not refused, since the response is only ever decoded as an image inside the
panel and the browser that named the URL could fetch it anyway.

### 7.5 Sound

Ported from the Python media widget: sink volume and output selection.
`pactl subscribe` stays as a subprocess.

The widget is the volume: a speaker that mutes on a click, then a groove
with a scale of five marks and a thumb to drag, which runs on to 6 pixels
from the right edge; the wheel over the widget steps it by 5%. The speaker
stands at 6 pixels and the groove starts at 28 (5). The output is chosen
from the widget's context menu, each sink by its description or the user's
name for it (below), the default one checked; a right-click anywhere on the
widget opens it, docked or popped out, and a widget with no sinks has none.
It was a drop-down under the volume until it moved to the context menu: like
the media source (7.4), it is set once and seldom changed. The speaker is
Photon 6.2.1's volume icon, built into the program rather than taken from
the Haiku icon theme, so that a render depends on nothing installed. Muted,
it is drawn faded.

Each output can carry an icon and a name of the user's, since the server
cannot tell speakers from headphones: a line-out or SPDIF port says what the
jack is, not what is plugged into it. The icon replaces the speaker, 16
pixels square, centred on the thumb's height, faded when muted like the
speaker; the speaker's place stays the click that mutes. The name replaces
the sink's description in the menu. Either left out falls back to the sink's
own. They are kept in `config.ini` `[sound]`, by sink name, as
`<sink>/icon` and `<sink>/name`: the icon is a theme icon name, such as
`audio-headphones`, or the absolute path of an image file. The settings page
(10) sets them, choosing the icon with KDE's icon dialog.

Output selection is a direct `pactl` call, where the Python widget went
through `FvwmCommand`, so the widget has no fvwm dependency.

The sink side is `pactl` alone, where the Python widget read with `wpctl`.
After each burst of `pactl subscribe` events about a sink or the server,
`pactl -f json info` and `pactl -f json list sinks` give the default sink and
every sink's volume; `pactl set-sink-volume`, `set-sink-mute` and
`set-default-sink` make the changes. Choosing an output sets the default
sink, which `@DEFAULT_SINK@` follows, so nothing is published to fvwm: the
`InfoStoreAdd media_output` goes. A subscription that ends, as it does when
pipewire-pulse restarts, is started again after two seconds, the wait
doubling to about a minute while the server stays away; nothing signals that
a server is back.

### 7.6 Tray

stalonetray in a `ForeignSlot`, launched and owned by the panel through
`QProcess`, offered only when `stalonetray` is on the path. A native XEmbed
host stays rejected for the reason recorded in `photon_tray.py`.

Its geometry is passed as command-line arguments built from the width, and its
color comes from its parent (below), so `stalonetrayrc` and its template go away:

    stalonetray --config /dev/null --parent-bg \
        --geometry Nx1 --max-geometry Nx0 --icon-size 22 --slot-size 26 \
        --kludges force_icons_size --skip-taskbar

N is how many 26-pixel slots fit across the widget less its 6-pixel inset on
each side (5). Verified against stalonetray 1.5.0's `--help` and man page:
every option `stalonetrayrc` sets has a command-line form. Those it sets to
stalonetray's defaults (`decorations`, `dockapp_mode`, `fuzzy_edges`,
`grow_gravity`, `icon_gravity`, `log_level`, `no_shrink`,
`scrollbars`, `tint_color`, `tint_level`, `transparent`, `vertical`,
`window_layer`, `xsync`) are left out. Without `--config`, stalonetray reads
`~/.stalonetrayrc` or `$XDG_CONFIG_HOME/stalonetrayrc` under its arguments,
so `--config /dev/null` keeps such a file out. No rc file is generated.

The tray outlives the panel, so that restarting the panel does not cost
every program its icon. stalonetray is started detached, in a session of its
own, and keeps running when the panel dies; its window comes out of the
panel through the save set (section 3) and stays up as an ordinary window,
for the user to close or leave. The panel marks the window it holds with
`_JIAN_TRAY_ARGUMENTS`, its command line joined by newlines. A panel that
holds no tray first looks for a listed stalonetray with that mark, which
tells one an earlier panel launched from anyone else's, and takes it back.
If its arguments are the ones the width calls for it is kept, as it is with
its icons; if not it is replaced as below. Removing the widget stops it.

`--parent-bg` gives stalonetray's window, and the icons in it, the background
of their parent. The parent is the panel's own window that Qt reparents the
tray into, which the slot learns from the `ReparentNotify`. Once the tray is
in it, and when the palette has held still (3.3), the panel sets that window's
background pixel to tone 0 and clears stalonetray's window with exposures,
which redraws the tray and its icons in place. Verified on Xvfb with a GTK3
`StatusIcon` docked: the same stalonetray, icon included, on the new color,
also after a panel restart. Nothing is restarted, so dragging a color in the
editor does not dock every icon again.

The panel replaces stalonetray when N changes. It starts the new one once the
old one's window is gone, so that the old has given up the selection. It
stops a stalonetray as a window manager closes one, with `WM_DELETE_WINDOW`:
stalonetray then hands its icons back before it exits. Verified in
`fvwm-rig`: a GTK `StatusIcon` docked again in the new tray, where
`KillClient` on the old one ended the icon's program with an X error. One that
exits on its own is reported and leaves the well empty until the next change
starts another. A stalonetray started while another runs takes the selection
from it, and the other deactivates.

The height follows the icons, as in the Python shelf. stalonetray's window
holds one child per icon and two 1x1 windows of its own. The widget counts
the icons with a `QueryTree` and one batch of `GetGeometry` when the slot
takes the window and after each `ConfigureNotify` on it, which stalonetray
causes whenever it gains or loses a row, and is as many 26-pixel rows as
they need at N across.

## 8. Palette

### 8.1 Model

`roles.j2` names about forty colors, most of them the face color lightened
or darkened by a number such as 0.134 or 0.207. Those numbers were measured
off a reference image one pixel at a time, which is why they look arbitrary:
they are. Ranked by perceptual lightness, the twenty-six face-derived roles
fall into about twelve clusters, and several pairs differ by an amount
nobody can see (`groove` and `trough_sh`, `face` and `face_alt`, `gutter`
and `well`).

So the palette is not a list of roles. It is:

- **A ramp**: twelve tones of one material, from near-black to near-white,
  with the face at tone 0. Generated from the face color in OKLCH, holding
  hue, stepping lightness, tapering chroma toward the ends. Steps are fine
  near the face, where bevels need subtle differences, and coarse far from
  it.
- **A handful of named colors** that are not shades of the face: ink, fill
  (meter and trackbar), selection, pager desk, and chrome, the window
  manager's color, which only exports use (9). Dim ink, for text that is
  disabled or set back, is not picked but mixed: an amount from 0 to 1 says
  how far it lies from the ink toward the face, in OKLab, so that it follows
  both. Selection ink, for text on the selection, is not picked either: it
  is whichever of the ink and the ramp's two ends lies farthest from the
  selection in lightness.

Approximate ramp, from today's palette (OKLab lightness):

| tone | L     | replaces                      |
| ---- | ----- | ----------------------------- |
| -6   | 0.30  | dark                          |
| -5   | 0.40  | header_glyph, tick_lo         |
| -4   | 0.50  | groove, trough_sh, sh         |
| -3   | 0.57  | frame_mid, groove_mid, btn_lo |
| -2   | 0.61  | trough, well_sh               |
| -1   | 0.645 | header_cell, gutter, well     |
| 0    | 0.676 | face, face_alt, header        |
| +1   | 0.71  | well_lip                      |
| +2   | 0.77  | face_hi                       |
| +3   | 0.82  | hi, btn_hi                    |
| +4   | 0.876 | thumb_hi                      |
| +5   | 0.91  | field                         |

Painters ask for tones by number: a sunken well is "outline -4, shadow -2,
floor -1, lip +1". Which tone a bevel edge uses is a fact about the bevel
and lives in the painter, not in the palette. Only a button's face takes
its tones from the palette, since they are the user's to choose. The
numbers that remain are the twelve lightness offsets, in one ordered table,
visible in the editor as one strip.

The user's controls, in order of reach:

1. the face color, which regenerates the whole ramp;
2. a contrast amount, which scales every offset;
3. a chroma amount, which scales the chroma of every tone on the ramp, the
   face included;
4. the button face's top and bottom tones;
5. any single tone, overridden with a literal color and resettable;
6. the named colors, and dim ink's amount.

The file stores exactly that:

```ini
[palette]
face=#a2948a
contrast=1.0
chroma=1.0
button_top=1
button_bottom=1
ink=#020200
dim=0.5
fill=#584a0c
selection=#...
pager_desk=#5c300e
chrome=#78340a

[override]
tone-2=#8c8078
```

Cost: the result will not match the measured reference to the pixel. Edges
that were 0.05 and 0.06 darker become the same tone. Golden images from the
Python shelf are therefore a visual reference for the port, not an exact
target.

**OPEN**: the exact tone count and offsets, settled in milestone 1 by
rendering the panel both ways and comparing.

### 8.2 Editor

In the settings window, in the manner of qt6ct:

- the ramp as one strip of twelve swatches with the face marked, contrast
  and chroma sliders under it, the button face's top and bottom tones under
  them, each picked from the ramp, and the named colors under that, each a
  swatch with its name, dim ink's under the ink's beside a slider for its
  amount, and selection ink's under the selection's;
- clicking a swatch opens a color dialog; the face's changes the face, any
  other's overrides that tone. A face picked there is taken as it is, and
  chroma goes back to 1. The panel follows the dialog as it moves and goes
  back if it is cancelled. An overridden tone carries a dot; Reset in
  its context menu, or the Reset button for the last tone clicked, puts it
  back on the ramp. Each swatch's tooltip says where its color comes from:
  the face, or set by hand;
- changes apply to the panel immediately and stay unsaved until Save, which
  writes `palette.ini` and a history copy; Revert restores the last saved
  state. The window's title carries a `*` and its footer says so while there
  are unsaved changes, and closing it then asks whether to save. A
  `palette.ini` changed on disk meanwhile becomes the saved state without
  taking the edit away.

### 8.3 Generation

In-process, no wallust and no parameters to tune. "From image":

1. scale the image down to 128 pixels on its long side by picking pixels,
   not averaging them, so that a small red seal stays red rather than
   blending into the paper around it. An image past 2560 pixels on its long
   side is decoded at that size where its format allows (JPEG), so that a
   32000-pixel scan takes about half a second; others past Qt's 256 MB limit
   are refused as too large;
2. cluster its pixels in OKLab: k-means with k = 16, seeded by k-means++
   from a fixed seed, so that an image always gives the same result. k-means
   spends several clusters on one large region, so clusters closer than 0.04
   are merged into the larger. These are the image's colors, shown on the
   page with their shares;
3. clamp each color into a face: lightness so that tone -6 stays above 0.2
   and tone +5 below 0.97 (0.576 to 0.736), chroma to at most 0.05, the hue
   kept. Colors whose faces differ by less than 0.03 in a and b and less than
   0.1 in lightness give one candidate, with the face of the most common of
   them, and they must cover 4% of the image between them. At most six,
   most common first. The face a candidate shows has its chroma C eased to
   0.035 * tanh(C / 0.035), so that a muted face keeps nearly all of its
   chroma and a strong one loses about a third;
4. take the named colors from the image's other colors (those covering at
   least 1%): selection is the color most unlike the face (distance in a
   and b plus its own chroma), the chrome the strongest, fill the most
   unlike the face of the rest, the pager desk the most common of the rest,
   and ink the darkest, brought to lightness 0.2 and chroma 0.03 at most.
   Selection, chrome and fill are not grey while the image has a color that
   is not, even if one color has to serve twice. Selection is kept 0.25
   darker than the face, since light text is drawn on it; the chrome is
   brought to a lightness between 0.3 and 0.42, so that the face and the
   title text (`chrome+1`) read against its title bars; fill and pager desk
   are moved 0.15 away from the face's lightness. An image of one color has
   no others, and its candidate keeps the stock named colors.
5. spread the named colors over the candidates. A color's score is divided
   by one more than the number of colors of its hue (within 30 degrees, or
   both under chroma 0.04) that the candidate has taken already or that
   earlier candidates gave the same role. Without this every candidate took
   the image's one strongest red and orange, and the rows told apart only
   by their quiet faces (issue #6).

The clamp is what makes these suggestions rather than results: an image's
colors are rarely a usable face as they stand, and every candidate is a
quiet face that the editor can push further. Measured in a release build on
the 2560x1440 wallpapers in `~/.fvwm/images/bg/`: decoding takes 12 to 67
ms, the clustering 4 to 13 ms, the choice well under a millisecond, so it
runs on the GUI thread. They gave one to six candidates: one for a painting
in shades of one ochre, two for a brown cloth with red and grey, six for a
photograph of a red gate under a blue sky, whose selections run red, orange,
red, blue, orange, red.

Each candidate is shown as its ramp strip plus named colors, chrome among
them, the face standing taller than the other swatches, as in the editor.
Picking one loads it into the editor as unsaved changes, its chrome
included: the owner wanted the window manager's color to come from the
picture too (issue #9). Nothing is written until Save.
This replaces `palette sweep`.

Existing `palette/schemes/*.json` are imported once at switch-over, one at
a time, with `jian --import-scheme scheme.json out.ini`, as `roles.j2`
maps them today: face from color7, ink from color0 with each sRGB channel
scaled by 0.1 (wallust's `darken(0.9)`), fill from color10 (`fill_mem`),
selection from color4, pager desk from color14, chrome from color1;
contrast and chroma 1, no overrides.
`tang-beige.json`, the scheme the live palette came from, imports as the
stock palette exactly.

### 8.4 Presets and history

Save As writes `palettes/<name>.ini`. The preset list shows each as a strip.
History lists timestamped saves, newest first, each restorable. Each Save
writes `palette.ini` and a copy as `history/<yyyyMMdd-HHmmss>.ini`; a second
save within the same second replaces that second's copy. History keeps the
50 newest. Loading a preset or restoring a copy puts it in the editor as
unsaved changes, as picking a candidate does.

## 9. Exports

The panel themes only itself by default. An export target writes the palette
into some other program's format, and is data, not code:

```
exports/fvwm/
  target.ini        destination path, command to run afterward
  template          the output file, with {name} placeholders
```

`target.ini` holds `destination`, where `~/` stands for the home directory,
`command`, run with `sh -c` after the file is written, and `enabled`, all
under `[target]`.

Substitution is plain replacement with a few format suffixes (`{face}`,
`{face:rgb}`, `{face:noHash}`, giving `#a2948a`, `162,148,138` and
`a2948a`). No conditionals, no arithmetic: all derivation already happened
in the palette model. Anything that needs a color the model lacks means
adding a named color, where it is visible in the editor.

Placeholders are tones and named colors: `{tone-6}` to `{tone+5}` with the
sign written, `{face}`, `{ink}`, `{dim}`, `{fill}`, `{selection}`,
`{selection_ink}`, `{pager_desk}`, `{chrome}`, and `{chrome-2}` to
`{chrome+1}`. A brace that does not open one of these is an error that stops
the export before anything is written; there is no escape, so a template
cannot hold a literal brace, and none of the shipped ones needs to.

Shipped targets, converted from the current templates: fvwm colorsets,
qt6ct, qt5ct, KDE, GTK 3, GTK 4. The fvwm chrome shades (`chrome_bg_deep`
and the rest of the second half of `roles.j2`) become a second, shorter ramp
generated from the chrome color, so the export has them: four tones,
`chrome-2` to `chrome+1`, the chrome at 0. Each holds the chrome's hue and
moves its lightness and chroma by the amounts that separate `chrome_bg`,
`chrome_bg_lift` and `chrome_glow` from `color1` in the stock scheme, the
only chrome shades the shipped templates use. `chrome_fg` and
`chrome_rust`, which mixed in `color3`, become tones of the chrome.

The program carries them as resources and copies them into `exports/` when
that directory does not exist, so that a user's edits and deletions there
stand. Each comes disabled. Where they write, and what runs after:

| target       | destination                                        | command                        |
| ------------ | -------------------------------------------------- | ------------------------------ |
| fvwm         | `~/.fvwm/colorsets`                                | `FvwmCommand 'Read colorsets'` |
| qt6ct, qt5ct | `~/.config/qt6ct/colors/jian.conf`, likewise qt5ct | none                           |
| kde          | `~/.local/share/color-schemes/Jian.colors`         | none                           |
| gtk3         | `~/.themes/Redmond97 Deer/gtk-3.0/gtk.css`         | none                           |
| gtk4         | `~/.config/gtk-4.0/gtk.css`                        | none                           |

qt6ct and qt5ct are pointed at their file once, in their own settings. The
old tool merged the KDE scheme into `kdeglobals` with `kwriteconfig6`;
`plasma-apply-colorscheme Jian` applies it once, but refuses a scheme
already in use, so it is not the KDE target's command. The fvwm target keeps
the `FVWM_PHOTON_*` variables, by the table in 8.1, since menus and modules
read them and the Python shelf does until switch-over; it drops colorsets
16 to 19, which nothing used. The roles the palette has no color for take
the nearest that it has, as they came out of the stock scheme: the CPU
meter's fill is `fill`, the tooltip is tone +5, a visited link is the pager
desk, KDE's negative, positive and neutral text are chrome, fill and ink.

Xresources is deferred: with wallust gone the palette holds no sixteen
terminal colors. **OPEN** whether to derive a terminal set later.

The settings window's Exports page lists the targets, each with a checkbox
for `enabled` and where it writes, over an Export button, which writes the
palette as edited to the enabled targets and is disabled while none is, and
an "Export on save" checkbox, kept in `config.ini` as `[exports] onsave`,
which does the same with the palette each Save writes. A target overwrites its destination after
copying the previous file into `history/<target>/`, named for the time, as
palette history is. A destination that already holds what the export would
write is left alone, so it is not copied either.

## 10. Settings window

One window, opened from the panel's context menu ("Settings…") or `jian
--settings`. Pages: Layout (side, width, spacing, widget order, edit mode
toggle), Palette (8.2), From image (8.3), Presets and History (8.4), Exports
(9), then one page per widget that returns a `settingsPage()`: Clock (its
two formats, each with its size beside it and a preview of the time in it,
and a sheet of the format tokens, each beside what it gives at the moment),
World View (its desks and the desk height), Tasks (the tile size, the
thumbnail height and floor, and whether pinned and minimized windows sit at
the bottom), Media (the source, as its context menu chooses it, the title
and subtitle formats, each with its size and a menu that inserts a field,
and the button height) and Sound (each output's icon and name).
It is part of the same process and edits the same objects the panel draws
from: the Layout page calls the panel's setters and writes `config.ini`, as
dragging the width does.

`--settings` reaches a running panel through a local socket,
`$XDG_RUNTIME_DIR/jian.socket`, next to the lock file that already keeps a
second panel from starting: a connection is the whole request, and nothing
is read from it. With no panel listening, `--settings` starts one with the
window open, so the window always has a live panel to show changes on. The
window's `WM_CLASS` is `jian-settings`, `Jian`, like a popped-out
widget's.

`jian.desktop`, installed to `share/applications`, runs `jian --settings`, so
a launcher opens the window whether or not the panel is running.

## 11. Build and test

- CMake, C++20, warnings as errors. Dependencies: Qt 6 (Widgets, DBus,
  Network), xcb, xcb-composite if 7.3 goes that way, KF6 IconThemes for
  KDE's icon chooser, which no desktop portal offers. All present on this
  machine.
- A development preset with AddressSanitizer and UBSan.
- `jian --only <widget>` runs one widget as a plain window, as tall as
  the widget asks to be.
- `jian --render out.png --fixture <dir>` draws the panel offscreen with
  canned data. Until there are fixtures, `--render out.png [--palette
  file.ini]` draws the default layout with a fixed time, font and screen
  size, foreign slots as empty wells, and
  `--render-sheet out.png [--palette file.ini]` draws a sheet of the painters
  and the ramp for the tone comparison.
- Qt Test for the pure parts: layout solver, palette derivation and file
  round-trip, export substitution, task ordering and overflow, `_NET_WM_ICON`
  decoding.
- Golden images from `--render`, compared exactly.
- `fvwm-rig` for anything that needs a window manager: struts, swallowing,
  page-switch timing.
- A Gentoo ebuild once it installs cleanly.

## 12. Later widgets, and what they need from this design

| idea                                 | requirement on the architecture now                                                                         |
| ------------------------------------ | ----------------------------------------------------------------------------------------------------------- |
| dockapp tray                         | `ForeignSlot` handles windows it did not launch; a slot can hold a grid of 64x64 foreign windows            |
| system monitor in the cputnik manner | none beyond the widget contract                                                                             |
| Winamp-style player                  | media's data sources (MPRIS, sink) stay separate classes from its painting, so a second face can reuse them |
| analyzer                             | none; a strip of the sound widget (section 12.1)                                                            |
| notes, pomodoro                      | per-widget persistent state in `config.ini`                                                                 |
| calendar and reminders               | none yet                                                                                                    |

### 12.1 Analyzer

A spectrum in the manner of Strawberry's Boom analyzer: bars that fall under
gravity, each with a peak cap that hangs and then drops. Not built. It
belongs in the sound widget (7.5) as a strip of its own, not in media, which
is full already.

The panel does not play the audio, and does not need to. Every PipeWire or
PulseAudio sink has a monitor source carrying what goes to the speakers, and
recording from `@DEFAULT_MONITOR@` follows the default sink as the output
choice changes it.

- **Capture.** `parec -d @DEFAULT_MONITOR@ --format=s16le --rate=44100
--channels=1 --latency-msec=20` under `QProcess`, read as it arrives, with
  the restart that the `pactl subscribe` reader already has. A libpipewire
  stream would cut latency and could follow one player instead of the whole
  sink, at the cost of a dependency and its loop; not worth it at first.
- **Spectrum.** 512 to 1024 samples under a Hann window, magnitudes gathered
  into log-spaced bands on a dB scale. A radix-2 FFT at this size is some
  thirty lines, so fftw is not needed. Pure logic, under Qt Test.
- **Paint.** A timer at 25 to 30 frames a second, running only while
  something plays and the strip is visible.

Known in advance: the monitor carries everything on the sink, notification
sounds and other players included. It is taken before the hardware volume on
most setups, so the bars do not shrink as the volume goes down. Latency
through `parec` is 20 to 40 ms. An open capture keeps the sink from
suspending, so it opens when MPRIS reports `Playing` and closes on pause.
