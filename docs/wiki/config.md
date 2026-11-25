# Config

`~/.config/jian/`, every file written by the GUI and editable by hand,
picked up through `QFileSystemWatcher` when changed on disk:

```
config.ini     shelf, items, per-item settings
palette.ini    the live palette
palettes/      presets, same format
history/       palette saves (50 newest), and history/<target>/ for exports
exports/       export targets
```

## config.ini today

INI through `QSettings`; a rewrite drops comments. Sections `[panel]`
(`side`, `width`, `spacing`, `widgets`, `popped`, `format`), `[popout]`
(window positions by id), and one per widget. Widgets are keyed by type, so
there is one of each.

- `format=1` marks files written since sound became a widget of its own. A
  file without it gets sound just after media, unless it has sound already
  or lacks media.
- Widgets named in `widgets` that cannot run here keep their place, so a
  shelf started without fvwm does not drop World View.
- `separator` and `separatorHeight` are no longer read and drop at the next
  save.
- `[media]` keys: `source` (a player's key; empty follows whichever played
  last), `title` (default `%title%`) and `subtitle` (default empty: no second
  field) as formats, `buttonHeight` (default 17) and `trackbar` (`true` or
  `false`, default `false`). `titleSize` and `subtitleSize` are no longer
  read and drop at the next save.
- `[sound]` `iconSize` is the height of the speaker and of the outputs'
  icons, 16 to 48 (default 16; a value outside it fails the load, as
  `spacing` does). Each output is a group of its own, `[sound]` `<sink>/icon`
  and `<sink>/name`.
- `[worldview]` `pager` (default off) swaps World View's own drawing for
  FvwmPager; `currentDesk` and `deskHeight` are the pager's alone.
- `[clock]` `formats` is the clock's list of QDateTime formats, the first
  that fits shown (default `ddd-dd hh:mmAP`, `hh:mm AP`, `HH:mm`); empty
  strings are dropped, and an empty list gives the default. Written as a
  list, so a format with a comma is quoted. `time`, `date`, `timeSize` and
  `dateSize` are no longer read and drop at the next save.
- `[tasks]` `pinnedAtBottom` and `minimizedAtBottom` are no longer read and
  drop at the next save: the pinned strip stays on top, minimized rows in
  opening order.
- `[popout]` holds the frame's position, written once a move has settled for
  half a second and on close. Qt takes a position as the frame's only when
  set before the window exists; placed by its inside, a window came up 11 px
  lower in `fvwm-rig` on every restart. No position yet: beside the shelf,
  level with the slot.

## Planned

TOML (toml++), a tree of workspaces, shelves and items, each item with its
type, name and its plug-in's settings (design/items.md). `config.ini` is
imported once.
