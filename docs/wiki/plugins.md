# Plug-ins: research

For design/items.md. Nothing built yet.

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
  item's own setters, so a change shows at once, and the item signals so the
  config is written.

New: orientation, icon form for collapsed mode, menu entries, a settings
store, access to the shared services (window list, PulseAudio, MPRIS).
