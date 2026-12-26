# Photon

What QNX Photon 6.2.1 does, read from its `/usr`, which the owner copied
from a VM to `docs/research/qnx-vm/usr` (local, not in git). Screenshots are in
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
  - World View: `Display windows frames:` Always, Never, or Depending (the
    default). Frames are the window rectangles, each a `PtLabel`: Never draws
    none; Depending draws none while a page's cell is under 18 px on its
    shorter side (decompiled `worldview.so`, `docs/research/ghidra/out/worldview.c`
    near the `== 2` test). Its windows can be dragged (`PhInitDrag`, flags
    `0x1f`); the button is not traced.

  New Item lists Drawer, Group, Separator, one entry per `.so` found, and
  `Browse...`. A plug-in that fails to load gets a page saying so with
  `Try again`.
- **Open, closed, auto-shown.** Closed is a 6 px strip that reserves 6 px.
  Auto-shown covers windows and still reserves only the strip; it closes
  250 ms after the pointer leaves, and at once after an action inside it.
- **Standard increments.** Thickness snaps to `26·floor((w+8)/26)+5`:
  31, 57, 83, 109, 135. Dragged to 6 px or less, the shelf closes. Items
  fill the thickness less the 6 px ridge on the inner side (photon-look.md).
- **Edges.** Shelves claim edges in config order from the free rectangle, so
  the first one listed takes the corners. muon has no order among its shelves:
  `corners` gives them to the sides or to the top and bottom. The window manager is told one
  thickness per edge (`WmSetScreenReserve`, `include/photon/wmapi.h`).
- **Short of room** separators shrink first, largest first, then the rest.
  The clock drops the date, then seconds, then AM/PM.
- **Groups** have a header: a 15×17 +/− button and the name. A **drawer** is
  a window of its own; while the pointer is in it, an auto-shown shelf
  stays open.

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
config parser, the edge and task-button models and the decompiles are in
`docs/research/` (not in git).
