# Plug-ins: research

For design/items.md. The settings store and the static plug-ins are built; loading
from the plug-in directories and the SDK are not.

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

## Static plug-ins

Built: each of the seven types is a Qt static plug-in, one CMake target per type
(`qt_add_plugin(clock STATIC CLASS_NAME ClockPlugin …)`, in `CMakeLists.txt`).
A target holds its widget's sources, a `src/widgets/<id>plugin.cpp` and a
`src/widgets/<id>.json`; what two types use (`ShelfWidget`, `ItemStore`,
`ForeignSlot`, the painters, `Pulse`, `Mpris`, `CoverArt`) stays in `jiancore`,
which the plug-ins link and which links none of them. Linking a plug-in target
links its `<target>_init` object, which registers it, so the program, `render`
and the tests only link the targets; `builtins` is the interface target that
names all seven. Checked with `tests/registry_test.cpp`, in both presets.

`src/sdk/itemplugin.h` is the interface, `Q_DECLARE_INTERFACE(ItemPlugin,
"jian.Item/1")`: `unavailable(const Services&)`, why the type cannot run, empty
if it can, and `create(const ItemContext&)`, which makes the item from the
palette, its `ItemStore`, the services and its parent. The JSON holds `id`
(config.ini's key), `name`, `description`, `fits` (`["side"]`) and `single`.

`src/widgets/catalog.cpp` is the registry. It reads `QPluginLoader::staticPlugins()`,
keeps those whose `IID` is the interface's, and takes the id and name from the
`MetaData` object without making the plug-in's instance. Qt gives the static
plug-ins in no order, so the catalog sorts them by a list of the built-ins' ids
and then by id.

`src/sdk/services.h` is what the program runs once: the window list (null without
X), and `pulse()` and `mpris()`, each made on the first request, shared by every
item that asks, and null without a window list, which is how `--render` and the
tests keep items from talking to PulseAudio or D-Bus. The program makes one in
`main.cpp`. Media and Sound take the `Mpris*` and `Pulse*` and start from what it
already holds, since a second item meets a service that has been running.

World View asks `fvwmReachable()` in its own `unavailable()`, and the tray looks for
stalonetray in its own: nothing else uses fvwm, so there is no fvwm service.

## What 12.3 needs

- The SDK is `ItemPlugin` and `Services` so far. It needs `ShelfWidget`,
  `ItemStore`, `Palette` and the painters too, which sit in `src/widgets`,
  `src/paint` and `src/palette`, and a CMake package for them.
- Modules found in the plug-in directories, with their metadata read before they
  are loaded, beside the static ones.

## To check

- `QStaticPlugin::metaData()` parses its JSON on each call, and `widgetName` runs for
  each entry of the edit overlay's paint. Unmeasured; cache in the registry if it
  shows.
