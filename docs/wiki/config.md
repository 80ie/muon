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
(window positions by id), `[exports]`, and one per item. Items are keyed by
type, so there is one of each.

- `Config` reads and checks the shelf's own groups, `panel`, `popout` and
  `exports`; a bad value in the first two fails the whole load. Every other
  group is an item's: `Config::items` keeps its keys as text (a list where the file has
  two or more values) and writes them back as they are, so a group whose item
  is missing, cannot run here or is unknown keeps its settings. A save
  replaces every item group in the file with `Config::items`.
- An item reads its group through its `ItemStore` when it is made (see
  plugins.md), each key on its own: one that is missing takes its default, and
  one that is bad takes it too, with one `qWarning` naming `group/key`; the
  rest of the file loads. A bad value stays in the file until the item
  writes that key.
- An item's keys reach the file once the item has written them, so a new file
  holds only what the user has changed.
- The keys an item no longer reads it removes from its store as it is made,
  and the program saves, so they are gone at the next start. Each is named
  with its item below.
- `format=1` marks files written since sound became a widget of its own. A
  file without it gets sound just after media, unless it has sound already
  or lacks media.
- Widgets named in `widgets` that cannot run here keep their place, so a
  shelf started without fvwm does not drop World View.
- `separator` and `separatorHeight` are no longer read and drop at the next
  save.
- `[media]` keys: `source` (a player's key; empty follows whichever played
  last), `title` (default `%title%`) and `subtitle` (default empty: no second
  field) as formats, `buttonHeight` (default 17, at least 1) and `trackbar`
  (`true` or `false`, default `false`). `titleSize` and `subtitleSize` are no
  longer read and drop when Media is made.
- `[sound]` `iconSize` is the height of the speaker and of the outputs'
  icons, 16 to 48 (default 16; a value outside it takes 16). Each output is a
  group of its own, `[sound]` `<sink>/icon` and `<sink>/name`; an output with
  neither says nothing and is left out.
- `[worldview]` `pager` (default off) swaps World View's own drawing for
  FvwmPager; `currentDesk` and `deskHeight` (at least 1) are the pager's
  alone.
- `[clock]` `formats` is the clock's list of QDateTime formats, the first
  that fits shown (default `ddd-dd hh:mmAP`, `hh:mm AP`, `HH:mm`); empty
  strings are dropped, and an empty list gives the default. Written as a
  list, so a format with a comma is quoted. `time`, `date`, `timeSize` and
  `dateSize` are no longer read and drop when the clock is made.
- `[tasks]` `tile`, `thumbnail` and `floor` (each at least 1). `pinnedAtBottom`
  and `minimizedAtBottom` are no longer read and drop when Tasks is made: the
  pinned strip stays on top, minimized rows in opening order.
- `[popout]` holds the frame's position, written once a move has settled for
  half a second and on close. Qt takes a position as the frame's only when
  set before the window exists; placed by its inside, a window came up 11 px
  lower in `fvwm-rig` on every restart. No position yet: beside the shelf,
  level with the slot.

## Planned

TOML (toml++), a tree of workspaces, shelves and items, each item with its
type, name and its plug-in's settings (design/items.md). `config.ini` is
imported once.
