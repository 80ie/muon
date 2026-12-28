# Config

`~/.config/muon/`, every file written by the GUI and editable by hand,
picked up through `QFileSystemWatcher` when changed on disk:

```
config.toml    shelves, items, per-item settings
config.ini     the old config, imported once and left as it is
palette.ini    the live palette
palettes/      presets, same format
history/       palette saves (50 newest), and history/<target>/ for exports
exports/       export targets
```

## config.toml

TOML through toml++ (3.4), keyed by item. A rewrite drops comments, and
toml++ writes tables and keys in alphabetical order, as here:

```toml
[exports]
onsave = true

[items.clock2]
name = "Berlin"
type = "clock"

[items.group]
items = [ "media", "sound" ]
name = "Music"
titlebar = false

[items.media]
position = [ 1220, 300 ]
window = true

[items.media.settings]
buttonHeightShare = 100
source = "spotify"
title = "%title%"

[items.sound.settings]
"alsa_output.pci-0000_00_1f.3.analog-stereo/icon" = "audio-headset"

[shelf.bottom]
autoshow = false
height = 58
items = []
open = true
spacing = 0
width = 160

[shelf.left]
autoshow = true
height = 32
items = [ "clock", "worldview", "tasks", "separator", "group", "tray" ]
open = false
spacing = 0
width = 179

[workspace]
corners = "horizontal"
font = "PrimaSans BT"
points = 8
quality = "plain"
scale = 1
style = "Roman"
```

- A shelf per screen edge: `[shelf.left]`, `[shelf.right]`, `[shelf.top]` and `[shelf.bottom]`
  (`Config::shelves`, a `ShelfConfig` each; the default is one on the right). Each is written in
  full: `width`, its thickness on the left or right edge (160), `height`, on the top or bottom
  (32), both kept while the shelf is closed, `open` (true), `autoshow` (false), `spacing` (0 to
  `tallestSpacing`), `standardincrements` (true) and `items`, the keys of its items in order.
  `name`, what the user calls the shelf, is written only when set, as an item's is. A table without
  `items` is an empty shelf. A table under `shelf` with another name warns `bad shelf.<name>`.
- `Shelves` (`src/panel/shelves.h`) owns the `Config` and a `Panel` for each entry of
  `Config::shelves`, in that map's order: top, left, right, bottom (Qt's values of `Qt::Edge`).
  `Shelves::joinShelves` tells each panel how thick all of them are and which have the corners,
  from which it finds the room it lies in (`shelfRoom`) and how it meets the others. Every change is
  written through `Shelves::save()`, which emits `changed`. `load()` takes a config without
  writing it: a panel whose edge stays is kept, others are deleted and made, and every panel is
  arranged again. `add` and `remove` change the shelves and save. Choosing a side on a shelf's
  page is `Shelves::move`, which takes the table and the panel to that edge, unless a shelf is
  there already. `muon --only` and `--render` take the first shelf alone.
- The older form, `edge` (`left`, or `right` by default), `width`, `spacing`, `scale` and `items`
  directly in `[shelf]`, still reads where there is no edge table, and is never written.
- `[workspace]` is written in full: `scale` (1 to `largestScale`, default 1; only X reads it), `corners`, whose
  the corners are where a side shelf meets one on the top or bottom (`horizontal`, the default, or
  `vertical` for the sides), and the workspace's font (`Config::font`, default PrimaSans BT, Roman, plain, 8) in the four keys and forms of an item's font with no prefix, read through
  the same `readFont` (so a bad one warns `workspace/<key>: bad value`). A missing or bad key
  keeps its default. An item's font takes from it each part it leaves unset. An item that wrote all four of its
  font's keys before they were optional keeps them as its own until each is set back to Default.
- `[items.<key>]` is one table per item that has anything to say, on the
  shelf or not: a removed item keeps its settings. `type` is only there where
  it differs from the key (an item's type is its key otherwise, so
  `clock2` above is a second clock); `name` is what the user calls the item, written
  only when set (an empty name, or one equal to the type's, is never kept: the item
  is then called its type's name); `window = true` puts the item in a window
  of its own; `position = [x, y]` is where that window was last; `padding`
  (0 to 20, default 0) is face above and below the docked item, ignored by
  Separator and popped-out windows and written only when not 0;
  `titlebar` (a boolean, default true for a group and false for every other type) puts
  Photon's header above the item's box and is written only where it differs from the type's
  default, so a group's says `titlebar = false` and a clock's `titlebar = true`; a value equal
  to the default is read as none, so a round trip drops it. `collapsed` (default false) shows
  the header alone, written only when set (a `collapsed` without a titlebar is ignored, and a
  popped-out window has neither); `settings` is the plug-in's; `items` is a group's (type
  `group`, `groupType` in `config.h`): the keys of its items in order, as a shelf's `items` are,
  groups among them, read only for a group and written only when not empty. An item
  with none of these has no table, and no table is written empty.
- A key of the settings stays flat: `<sink>/icon` is one quoted key, not a
  nested table.
- `Config` keeps each item's type, name, padding, settings and, for a group, items
  (`ItemConfig::items`) in `Config::items`, by key, and gives `typeOf(key)`, `setType(key, type)`,
  `newKey(type, order)` (the key for a new item of a type, see plugins.md), `settings(key)`, `setSettings(key, values)`, `name(key)` and
  `setName(key, name)`, `padding(key)` and `setPadding(key, padding)`, `titlebar(key)`, `setTitlebar(key, on)`,
  `collapsed(key)` and `setCollapsed(key, shut)` (`ItemConfig::titlebar` is unset where the
  item's type decides: `titlebar(key)` gives on for a group, off otherwise, and `setTitlebar`
  keeps a value only where it differs), `groupItems(key)` and `setGroupItems(key, keys)`, and
  `setGroups(groups)`, which gives each group in the map its items and every other group none;
  an `ItemConfig` with nothing in it is dropped. `withGroupItems(keys)` is the keys with each
  group's items after it, and `placed()` that for every shelf. On a panel's `arranged`, `Shelves` writes
  every shelf's items, `poppedOut` and `setGroups` of all panels' `groups()`, so a group taken off the shelf has its list cleared, and the
  groups inside it theirs.
  `windowPositions` is kept up to date by the lineups themselves.
  A save writes every item from `Config::items`, `poppedOut` and
  `windowPositions`, so an item that is missing, cannot run here or is unknown
  keeps its settings.
- A settings value reads as text, an integer (`qlonglong`), a flag, a real,
  or a list of text (empty too). A table, a date or a mixed list is left out
  with a warning. `ItemStore` keeps these forms and `Config` writes each as
  its own (`QStringList` and `QVariantList` as a list of text, any integral
  type as an integer, anything else as text).
- Reading checks each value where it enters. A file that does not parse gives
  one `qWarning` with the path, toml++'s description and the line, and no
  config (the panel runs on the defaults, as for any bad file). Any other bad
  value, at any depth, takes its default with one `qWarning` naming it,
  `<path>: bad shelf.left.width`, and the rest loads: this includes a table of the
  wrong kind and an item table that is not a table. Empty strings in
  a shelf's `items` and a group's `items` are dropped. A `type` equal to its key is
  read as none, so a save and a load give the same config.
- Each shelf is a tree, `ShelfConfig::items` its top level, and a key is placed at most once
  over all of them. Reading walks the shelves in order, each group's items right after the group,
  and drops a key from any place after its first, with one `qWarning` each,
  `<path>: media placed twice, dropped from items.group.items` (or `shelf.bottom.items`). A group listed in itself, directly or through other groups, is one such. A
  group left with nothing to say is dropped too. Groups off every shelf are not walked, and their
  lists are dropped without a warning, as a removed group's are (`setGroups`): a group put back
  on the shelf starts empty, and cannot bring back an item that is on the shelf already.
  `poppedOut` is the items with `window = true` that are on a shelf, at any depth, in that
  order. In `tests/configtoml_test.cpp`.
- Items are written through `QSaveFile`, warning `<path>: cannot write` once
  on failure.
- An item reads its settings through its `ItemStore` when it is made (see
  plugins.md), each key on its own: one that is missing takes its default,
  and one that is bad takes it too, with one `qWarning` naming `item/key`;
  the rest of the file loads. A bad value stays in the file until the item
  writes that key.
- An item's keys reach the file once the item has written them, so a new file
  holds only what the user has changed.
- The keys an item no longer reads it removes from its store as it is made,
  and the program saves, so they are gone at the next start. Each is named
  with its item below.
- Widgets named in a shelf's `items` that cannot run here keep their place, so a
  shelf started without fvwm does not drop World View.
- `[popout]` is now `position`: the frame's position, written once a move has
  settled for half a second and on close. Qt takes a position as the frame's
  only when set before the window exists; placed by its inside, a window came
  up 11 px lower in `fvwm-rig` on every restart. No position yet: beside the
  shelf, level with the slot.

A font in an item's settings is four keys, each with the prefix the item names for it
(`sdk/fontgroup.h`): `<prefix>Font`, `<prefix>Style`, `<prefix>Quality` and `<prefix>Points`,
and `font`, `style`, `quality` and `points` with no prefix. `Font` is a family, or `Text` or
`Fixed` for the desktop's fonts; `Style` is one of the family's styles; `Quality` is `desktop`,
`smooth` or `plain`; `Points` is 4 to 72. Each key is optional: a part whose key is missing is
Default, the workspace's (`[workspace]`), and so is one whose key is bad, with a warning. Writing an unset part removes
its key (`ItemStore::set` takes an invalid value as a removal). Media's, say:

```toml
[items.media.settings]
titleFont = "Fixed"
titlePoints = 10
titleQuality = "plain"
titleStyle = "Bold"
```

Settings, by the item's type:

- `media`: `source` (a player's key; empty follows whichever played last),
  `title` (default `<b>%title%</b>`) and `subtitle` (default `%artist%`;
  empty for no second field)
  as formats, the one font of both in the four keys `titleFont`, `titleStyle`,
  `titleQuality` and `titlePoints` (each part default the workspace's),
  `buttonWidthShare` (25 to 100, default 75) and `buttonHeightShare` (50 to
  150, default 75) in percent, `trackbar` (a flag, default off), and
  `alignment` (`left`, `center` or `right`, default `left`; a bad value is
  left).
  `buttonHeight` (pixels), `titleSize`, `subtitleSize` and `subtitleFont`,
  `subtitleStyle`, `subtitleQuality` and `subtitlePoints` are no longer read
  and drop when Media is made.
- `sound`: `iconSize` is the height of the speaker and of the outputs' icons,
  16 to 48 (default 16; a value outside it takes 16). Each output has two
  keys, `<sink>/icon` and `<sink>/name`; an output with neither says nothing
  and is left out.
- `worldview`: `pager` (default off) swaps World View's own drawing for
  FvwmPager; `currentDesk` and `deskHeight` (at least 1) are the pager's
  alone. `icons` (a flag, default on) draws window icons, or with the pager
  sends its `MiniIcons`; `frames` (`always`, `never` or `size`, default
  `size`; anything else is `size`) is when muon draws the windows, and
  the pager ignores it. Off X there is no FvwmPager and `pager` counts as off.
- `clock`: `lines`, a list of strftime formats, one to a line of the clock (default
  `[ "%a-%d %I:%M%p" ]`; `%%` is a percent sign). Line n's font is `line<n>Font`, `line<n>Style`,
  `line<n>Quality` and `line<n>Points`, n from 1 (each part default the workspace's). Without
  `lines`, an older clock's `showDate`, `showSeconds`, `ampm`, `font`, `style`, `quality` and
  `points` are read as one line; the first edit writes `lines` and drops them, and with them
  `formats`, `time`, `date`, `timeSize` and `dateSize`, which are no longer read.
- `tasks`: `taskHeight` (24; 22 to 64; a row's button at Photon's 8 pt PrimaSans BT, in a column only),
  `tile` (32, a pinned tile's height), `thumbnail` (136) and `floor` (80),
  each of the last three at least 1; `themeIcons`, a flag (off); and the
  title's font as `titleFont`, `titleStyle`, `titleQuality` and
  `titlePoints` (each part default the workspace's). `pinnedAtBottom` and
  `minimizedAtBottom` are no longer read and drop when Tasks is made: the
  pinned strip stays on top, minimized rows in opening order.

## Importing config.ini

`config.ini` was QSettings' INI: `[panel]` (`side`, `width`, `spacing`,
`scale`, `widgets`, `popped`, `format`), `[popout]` (window positions by id),
`[exports]`, and a group for each item, keyed by type, so one of each.
`src/panel/configini.cpp` reads it, and nothing writes it: it is never
renamed or deleted either.

- The program reads `config.toml` if there is one; else, if there is a
  `config.ini`, `importConfigIni()`; else the defaults. When there was no
  `config.toml`, a `config.ini` was there and its import succeeded, `runPanel`
  saves the imported config to `config.toml` at once, and from then on only
  `config.toml` is read. If the import fails the panel runs on the defaults
  and writes no file until something changes.
- A bad `panel` or `popout` value fails the whole import, as it failed the
  whole load. `separator` and `separatorHeight` are not read, so they are
  gone from the new file.
- `format=1` marks files written since sound became a widget of its own. A
  file without it gets sound just after media, unless it has sound already or
  lacks media. The TOML file has no such rule.
- An item's keys keep their forms: text that is exactly an integer's canonical
  form (`28`, not `007`, `+5` or `-0`) becomes an integer, `true` and `false`
  a flag, a list stays a list, the rest text. QSettings gives `a\icon` as the
  key `a/icon`, which is what the new file holds.
- Every group that is not `panel`, `popout` or `exports` is an item whose
  type is its key.

## toml++ header-only, without exceptions

The Gentoo toml++ library was built with exceptions, and muon uses none. The
library exports only the throwing `toml::v3::ex::parse` and `parse_file`; the
non-throwing `noex` ones are not in it. So `muoncore` takes the headers alone
and not the imported target: `TOML_HEADER_ONLY=1` and `TOML_EXCEPTIONS=0`,
with the include directories from the target's property, in `CMakeLists.txt`.
Only `src/panel/configtoml.cpp` (reading) and `configtomlwrite.cpp` include toml++. With exceptions off `toml::parse`
gives a `parse_result`, and `loadConfig` checks it.

Verified, 2026-11-25:

- `nm -DC /usr/lib64/libtomlplusplus.so | grep 'toml::v3::ex::'` lists eight
  functions, all `parse` and `parse_file`; `grep -c noex` gives 0.
- `nm -DC build/dev/lib/libmuon.so` has no `toml::v3::ex::` symbol and some
  weak `toml::v3::noex::` ones, and `ldd` on it shows no `libtomlplusplus`.
- The dev build, run on an `Xvfb` for 8 s with `HOME`, `XDG_CONFIG_HOME` and
  `XDG_RUNTIME_DIR` in a scratch directory holding a `config.ini` with the
  panel, exports and four items' groups: it wrote a `config.toml` with the shelf and each item's
  settings (numbers and flags as numbers and flags), and `config.ini` kept its
  checksum. A second run read the `config.toml`, whose edited `width` stayed,
  and imported nothing.
- `tests/configini_test.cpp` imports that file, saves it and reads it back
  equal.
