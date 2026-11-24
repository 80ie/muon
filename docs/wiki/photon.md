# Photon

What QNX Photon 6.2.1 does, read from its `/usr`, which the owner copied
from a VM to `qnx-usr/usr` (local, not in git). Screenshots are in
`docs/design/imgs/`. Everything was read as data: decompiled with objdump
and Ghidra, PhAB sections parsed, strings dumped, models checked against
screenshot pixels. Addresses are in the named file. Researched 2026-11-24.

## The shelf

- **Files.** `photon/bin/shelf`; plug-ins in `photon/dll/shelf/*.so`;
  config `~/.ph/shelf/shelf.cfg`, falling back to
  `photon/config/shelf/shelf.cfg`.
- **Config.** A tree of `keyword { key = value … children }` with keys in a
  fixed order. The root (All Shelves) holds `snap`; then Shelf Sets
  (`console`, named Workspace in the shipped file), Shelves, and Groups,
  Drawers, Plug-ins, Separators, which nest. A plug-in's settings follow its
  `external = path.so` line as raw bytes, with `{ } \` escaped.
- **Shelf Set** is a set of virtual desktops, not a monitor: `mask` has one
  bit per console (nine), `allpos` takes all of them. Nothing in the config
  names a monitor.
- **Plug-in interface.** Each `.so` exports one table, `PshCallsTab100`
  (100 is the interface version), of ten entries:
  - name, and init and fini;
  - create, which may refuse: Volume and CD Player allow one instance;
  - destroy, and save, which writes the plug-in's own struct;
  - size hints (minimum, preferred, maximum);
  - populate a pane the shelf made, told whether the shelf is vertical;
  - build the settings page, and apply it.

  The shelf also lends a service table: popups for balloons and measuring,
  and "action done, close the shelf or drawer around me". A plug-in gives
  only its name: no icon, description, orientation or id. Every plug-in
  shares one icon and one sentence. A saved struct whose leading size
  differs from the plug-in's own is silently replaced by defaults.
- **Settings pages.**
  - Shelf: the edge (four toggles on a 91 px square), `Shelf is Open`,
    `Auto-Show Collapsed Shelf`, `Resize by Standard Increments`. No size
    field.
  - Group and Drawer: a name.
  - Clock: Show Date, Show Seconds, AM/PM, a font.
  - Taskbar: Show Balloons, two color wells, a font.
  - Launcher: command, `Browse...`, icon and text / icon only / text only,
    large icon, a font.
  - World View: when to draw window frames.

  New Item lists Drawer, Group, Separator, one entry per `.so` found, and
  `Browse...`. A plug-in that fails to load gets a page saying so with
  `Try again`.
- **Open, closed, auto-shown.** Closed is a 6 px strip that reserves 6 px.
  Auto-shown covers windows and still reserves only the strip; it closes
  250 ms after the pointer leaves, and at once after an action inside it.
- **Standard increments.** Thickness snaps to `26·floor((w+8)/26)+5`:
  31, 57, 83, 109, 135. Dragged to 6 px or less, the shelf closes. Items sit
  3 px in from each long side.
- **Edges.** Shelves claim edges in config order from the free rectangle, so
  the first one listed takes the corners. The window manager is told one
  thickness per edge (`WmSetScreenReserve`, `include/photon/wmapi.h`).
- **Short of room** separators shrink first, largest first, then the rest.
  The clock drops the date, then seconds, then AM/PM.
- **Groups** have a header: a 15×17 +/− button and the name. A **drawer** is
  a window of its own; while the pointer is in it, an auto-shown shelf
  stays open.

## Look

Measured on screenshots taken at 16 bits, so values are within one 5-6-5
step.

- **Defaults** (`libph.so.2` `basic_dflts`; the HTML docs are wrong here):
  face `d8d8d8`, text black, a 1 px outline `4b4b4b` outside the bevel of
  every widget, contrast 20, bevel contrast 20, text fields `f4f4f4`,
  balloons `feffb1`, active titlebar `5c8bdf`, desktop `bdbdaa`.
- **Light and dark** are the color ±n on each sRGB channel, clamped
  (`PgCalcColorContrast`). Flat widgets: face ±20, `ececec`/`c4c4c4`.
  Buttons: a vertical gradient face+20 to face−20, bevel face ±40,
  `ffffff`/`b0b0b0`. On light and mid faces ±20 is about ±0.062 OKLab L,
  close to one jian tone and a half. The window frame uses ±50 and ±60 the
  same way.
- **Edges, outside in.** Etch, outline, bevel.
  - Etch: translucent lines over what is behind, black at 20/256 on top and
    left, white at 40/256 on bottom and right; the top-right and bottom-left
    corner pixels are left alone.
  - Bevel: 1 px, light top and left, dark bottom and right; the top-right
    and bottom-left corner pixels are dark.
  - A model of these rules reproduced all 1454 edge pixels of a screenshot
    button.
- **Separator** (PtSeparator, etched in): 2 px, face−20 then face+20, dark
  above or left.
- **The shelf's spare room** between items is a sunk panel, not a
  PtSeparator. From outside: a darker translucent line, the outline, a 1 px
  dark line on top and left only, fill `c0c0c0`. Two of its values come
  from data not decoded.
- **Icons.**
  - The settings tree uses eight 18×17 icons: plug, group, drawer,
    separator, shelf, shelf set, all shelves, and one unused.
  - Pages carry a 34×48 or 41×46 picture.
  - Launchers, the launch menu and task rows show each program's own 24×18
    icon at native size; large launchers show its 48×48 one.
  - Small icons are pixel art: a 1 px black outline, light from the upper
    left, about three tones per hue, almost no dithering, a flat grey shadow
    to the lower right. The 48×48 ones are painted scenes.
- **Fonts.** `TextFont`, `MenuFont`, `TitleFont` and `BalloonFont` are
  PrimaSans BT; `FixedFont` is PrimaSans Mono BT (`font_repository/fontmap`).
  Sizes are points at 96 dpi, unsmoothed: `TextFont08`, the shelf's font, is
  11 px. Config stores the alias, so changing a desktop font moves every
  item that uses it.

## Settings conventions

- **Tree** (PtTree): filled triangles, no +/− boxes; rows 22 px apart,
  13 px indent, faint guide lines; dropping reports above, below or inside,
  and the program can refuse inside.
- **Font selector** (PtFontSel): `Font:`, `Style:` (Plain, Bold, Italic,
  Bold & Italic), `Quality:` (plain or anti-aliased), `Size:`, a sample.
- **Apply, Done, Cancel.** Nothing changes until Apply or Done; Cancel
  cannot undo an Apply. The shelf's settings put Apply and Remove on each
  page, Cancel and Done on the window.
- Labels end in a colon; menu entries that open a dialog end in `...`.

## Research files

Reports, contact sheets of every icon, swatches of the `.pal` palettes, the
config parser and the edge model were written to a session scratchpad on
2026-11-24 and may be gone; the facts above stand without them, and can be
rederived from `qnx-usr`.
