# Plug-ins: research

For design/items.md. The settings store is built; the rest is not.

## Prior art

- **LXQt panel** (Qt Widgets, closest to us). Each plug-in is a `.so`
  exporting `ILXQtPanelPluginLibrary`, Qt interface id
  `lxqt.org/Panel/PluginInterface/3.0` (older releases used `lxde-qt.org`),
  whose `instance()` builds an `ILXQtPanelPlugin` from a startup-info struct:
  the panel, the plug-in's settings and its `.desktop` metadata. The plug-in
  gives `widget()`, `configureDialog()`, `flags()` (single instance, has a
  config dialog, …), `isSeparate()`, `isExpandable()` (takes spare room,
  like a separator), and `realign()`, which the panel calls when its
  geometry or line count changes. The panel answers `isHorizontal()`,
  `iconSize()`, and where to put a popup. Source:
  https://sources.debian.org/src/lxqt-panel/2.1.4-1/panel/ilxqtpanelplugin.h
- **xfce4-panel**: in-process `.so` plug-ins, or external ones run as their
  own process and embedded over X, so a crash takes down only the plug-in.
- **Plasma**: QML packages, shared as text through the KDE Store; no ABI.

## Mechanism

`QPluginLoader` with `Q_PLUGIN_METADATA(IID … FILE "item.json")`. The JSON
is readable without loading the library (`QPluginLoader::metaData()`), so
New Item can list types, icons, descriptions and orientations without
running plug-in code. Version the IID (`jian.Item/1`) and bump it when the
interface breaks: Qt then refuses a mismatched plug-in before any call. The
loader also refuses one built against an incompatible Qt.

A C++ plug-in only works with the jian SDK headers and Qt it was built
against, so sharing is as source, built against an installed SDK (headers
plus a CMake package). Loading a `.so` runs its code with jian's rights;
Browse… should say where the file came from, no more.

## From the current contract

What `ShelfWidget` asks of a widget today carries over:

- `heightForWidth`, `minimumHeightForWidth`; becomes a length for a given
  thickness, on either axis.
- `wantsSpare`; only separators answer yes now.
- `wantsSpacing`; tasks and separators say no; tasks run to the rules.
- `wantsBox`; separators say no and take the whole slot, not the raised box.
- `paletteChanged` repaints; `paletteSettled` hands colors to other programs
  once the palette has held still for 300 ms, so a drag in the editor
  repaints at every step but sends fvwm or the tray only the color it stops
  on.
- `settingsPage`; becomes titled groups. A page changes its item through the
  item's own setters, so a change shows at once, and the item writes it to its
  settings store, which signals so the config is written.

New: orientation, icon form for collapsed mode, menu entries, access to the
shared services (window list, PulseAudio, MPRIS).

## Settings store

Built: `src/widgets/itemstore.h`. `ItemStore` is one item's group of
`config.ini`: keys to text, or a list of text where there are two or more
values, exactly as `QSettings` reads them. `value()`, `integer(key, least,
most)` and `flag(key)` read (the last two give none for a missing key and
warn `group/key: bad value` for a wrong one), `set()` and `remove()` write,
and `changed()` follows a write that changed something. The program makes one
in `createItem` (main.cpp) from `Config::item(id)`, connects `changed` to
`Config::setItem` and `saveConfig`, hands it to the item's constructor and
gives it to the item as a child. An item takes the settings it uses in its
constructor, drops the keys it no longer uses, and writes a whole group
through `set()` when its page changes one, so a change is one signal and one
save. `--render` and `--only` make a store the same way and connect nothing.

Plug-ins will see `ItemStore` as it is: nothing in it names `Config`.
Tested in `tests/itemstore_test.cpp`, and each item's reading in its own test
file.
