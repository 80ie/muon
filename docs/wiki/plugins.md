# Plug-ins: research

For design/items.md. The settings store, the SDK library and the built-ins as modules
found in the plug-in directories are built.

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
running plug-in code. Version the IID (`muon.Item/6`) and bump it when the
interface breaks: Qt then refuses a mismatched plug-in before any call. The
loader also refuses one built against an incompatible Qt.

A C++ plug-in only works with the muon SDK headers and Qt it was built
against, so sharing is as source, built against an installed SDK (headers
plus a CMake package). Loading a `.so` runs its code with muon's rights;
Browse… should say where the file came from, no more.

## From the current contract

What `ShelfWidget` asks of a widget today carries over:

- `heightForWidth`, `minimumHeightForWidth`: the natural and least length in a column, which
  is also what a popped-out window shows. `widthForHeight`, `minimumWidthForHeight`: the same
  on a top or bottom shelf, asked only of an item whose type fits `horizontal`; the default is a
  square, and the least is the natural. Adding them changed the vtable, so the IID went to
  `muon.Item/5`.
- `wantsSpare`; only separators answer yes now.
- `wantsSpacing`; tasks and separators say no; tasks run to the rules.
- `wantsBox`; separators say no and take the whole slot, not the raised box.
- `side()`, the shelf's side, which the panel gives every widget with `setSide()` when it is put
  on the shelf and whenever the shelf changes sides (`Lineup::make`, `Lineup::setSide`), with
  `sideChanged`. A widget in a window of its own is on a left or right side whatever its shelf's.
- `workspaceFont()`, the workspace's font (config.md), which the panel hands every widget,
  docked or in a window, with `setWorkspaceFont()` when it makes it and whenever it changes
  (`Lineup::make`, `Lineup::setWorkspaceFont`; `Shelves`, `--only`, `renderPanel`).
  A change emits `workspaceFontChanged(font)`, a signal rather than a virtual so that an
  item's Font group on an open settings page follows it too, connected for as long as both
  live; the item connects its own re-layout to it. The member changed `ShelfWidget`'s
  layout, so the IID went to `muon.Item/4`.
- `paletteChanged` repaints; `paletteSettled` hands colors to other programs
  once the palette has held still for 300 ms, so a drag in the editor
  repaints at every step but sends fvwm or the tray only the color it stops
  on.
- `settingsPage`; becomes titled groups. A page changes its item through the
  item's own setters, so a change shows at once, and the item writes it to its
  settings store, which signals so the config is written.

New: icon form for collapsed mode, access to the shared services (window
list, PulseAudio, MPRIS). Menu entries are built (see Menus).

## Settings store

Built: `src/widgets/itemstore.h`. `ItemStore` is one item's settings, the table
`items.<key>.settings` of `config.toml`: keys to the forms the config file keeps, so that a
value reads back as it was written. That is a list of text of any length (a `QVariantList`
becomes one), a flag, a number (`qlonglong`, whatever integral type was set), a real, or
text. `value()`, `integer(key, least, most)` and `flag(key)` read (the last two give none
for a missing key and warn `<item key>/<key>: bad value` for a wrong one, and take the
number or flag in its own form or as text), `set()` and `remove()` write (`set()` removes a key
whose value is invalid, so that one write can both set and drop), and `changed()`
follows a write that changed something, a change of form included. `Shelves::makeItem`
makes one from `Config::settings(key)`, connects `changed` to
`Config::setSettings` and `save()`, hands it to the item's constructor and gives it to
the item as a child. An item takes the settings it uses in its constructor, drops the keys
it no longer uses, and writes a whole group through `set()` when its page changes one, so a
change is one signal and one save. `--render` and `--only` make a store the same way and
connect nothing.

Plug-ins will see `ItemStore` as it is: nothing in it names `Config`.
Tested in `tests/itemstore_test.cpp`, and each item's reading in its own test
file.

## Fonts for items

`paint/font.h` has `FontChoice` (family, style, quality, points) and `font(choice)`, which gives
the `QFont`; `textChoice()` and `fixedChoice()` are the shelf's own two. An item keeps its font as
`FontParts`, the same four parts each optional, and draws in `filled(parts, workspaceFont())`: each
unset part is the workspace's, and a style the resulting family lacks becomes the family's regular
face, the first that `QFontDatabase::font(family, style)` gives normal weight and
`QFont::StyleNormal` (`QFontDatabase::italic()` says false for PrimaSans BT's Oblique), else its
first (`font_test`). `sdk/fontgroup.h` has Photon's font selector, `FontGroup(palette)`, a section
titled Font Style & Size, and the two functions that keep the parts in an item's store:
`readFont(store, prefix)` and `fontValues(prefix, parts)`, for `ItemStore::set`, an unset part as
an invalid value so that its key goes. The keys are in config.md. An item's group gets
`setBase(workspaceFont())`, the font its unset parts take, and follows `workspaceFontChanged` with
it: Font, Style and Quality then start with Default, and Size shows Default at one below its least
(`setSpecialValueText`), the box widened from Photon's 60 px to its size hint so that the word
fits. Without a base, as on the Workspace page (`settings/workspacepage.cpp`), the group has no
Default. Style lists the faces of the family in effect, the item's own or the base's, and a style
that family lacks shows as the face it draws in. `setParts()` does not announce, `chosen(parts)`
follows the user's changes, the sample shows the parts over the base, and the item sets its text.
An item keeps one font, whatever kinds of text it draws: Media's is the title's and the subtitle's.

## Sections on a page

`sdk/section.h` has `Section(title, palette)`, Photon's gradient title strip over a `body()` layout
for the controls, and `Sections(palette)`, which `add()`s sections side by side with Photon's rule
between each two: a section with a stretch of 0 keeps its natural width, the others share the rest.
A page is a `Sections`; `FontGroup` is a `Section`. They keep the palette by reference, as items
do. Measured in photon-look.md.

`Rows` is the form layout for a section's controls: a label with its control, the labels
right-aligned, the controls `controlHeight` (27) tall and 3 px apart, a check box 24 tall so that
check boxes also fall 27 apart. Give each label its colon. `Body` is the page of an item with no
font, a `Rows` with its labels left-aligned under no strip. Tasks is `Sections` of Display Options
and the font group. Media, whose title and subtitle fields are too wide for a column beside the
font group (its page would open the window 44 px wider), stacks them in one column: each section
paints its own divider above its strip. Sound and World View are a `Body`.

## The item interface and services

`src/sdk/itemplugin.h` is the interface, `Q_DECLARE_INTERFACE(ItemPlugin,
"muon.Item/6")`: `unavailable(const Services&)`, why the type cannot run, empty
if it can, and `create(const ItemContext&)`, which makes the item from the
palette, its `ItemStore`, the services and its parent. The JSON holds `id`
(the type's id, which an item names in `type`, or by its key where it has none; the
item's key is separate), `name`, `description`, `icon`, `treeIcon`, `fits` (`side`, `horizontal`) and
`single`. `Catalog` keeps `name`, `description`, `icon`, `treeIcon`, `fits` and `single` in each
`ItemType`, read from the metadata without loading the plug-in, and `fitting(shelf, offered,
placed)` gives the ids that fit `shelf`, are in `offered` and are not a `single` one whose id is
in `placed`, in the catalog's order (`registry_test`).

`description` is Photon's flavor text for the type, one sentence; one with none gets Photon's
generic one, `This item type is a plugin. A shelf plug-in adds functionality to your shelf.`
(settings.md, Icons). Only Separator has its own, `A separator takes up unused space.`
`icon` is the resource path of the large picture the item's page shows beside the description,
and `treeIcon` that of the small one in the settings tree. A type that names none gets
`:/icons/bin__shelf__new_plugin.wgtp__000.png` and `:/icons/settings_tree_plugin.png`, Photon's
generic plug-in pair, as does an id the catalog does not know. `Catalog::icon(id)` and
`treeIcon(id)` give them as `QPixmap`s. The built-ins name theirs in the resources of
`libmuon.so` under Photon's file names: Separator both (`new_sep`, `db.wgtp__011`), World View
the large one (`new_world`), Media the large one (`bin__phplay__Icon.wgti__000`).

The metadata is read without loading the plug-in, so a path into the plug-in's own resources
does not resolve until it loads, and `Catalog::icon` gives a null pixmap for it. A plug-in that
wants its own picture before then names a path in muon's resources, or none. (The large pairs of
Separator and plug-in, and of World View and Shelf, are the same pixels in Photon's files, so a
test cannot tell them apart by their pixels; `magick compare -metric AE` gives 0 for both.)

`src/sdk/services.h` is what the program runs once: the window list, `windows()`, an abstract
`WindowModel`, null on a desktop that gives none; `xWindows()`, the same list where it is X's, for
the items that hold X windows, the tray and the pager (the split took the IID to `muon.Item/6`);
and `pulse()` and `mpris()`, each made on the first request and shared by every item that asks. The
program makes one in `main.cpp`. A default `Services` is not `live()` and has none of them, which is
how `--render` and the tests keep items from talking to PulseAudio or D-Bus. Media and Sound take
the `Mpris*` and `Pulse*` and start from what it already holds, since a second item meets a service
that has been running.

An item that lacks something on a live desktop says so in its own `unavailable()`: Tasks a window
list, World View too and, on X, `fvwmReachable()`, the tray X and stalonetray. X's window model sends fvwm
what World View asks of it.

## The SDK library and the modules

Built (12.3). `muoncore` is `libmuon.so` (SOVERSION 0), a shared library holding what
the program shares with plug-ins and with itself: palette, painters, fonts,
`ItemStore`, `Services`, `ShelfWidget`, the window model and X code, `Pulse`, `Mpris`,
`CoverArt`, `ForeignSlot`, the panel and the settings window. Everything is exported
(default visibility, no export macro). Outside the tree its target is `muon::muon`, from the
CMake package `muon` (`find_package(muon)`, installed in `lib/cmake/muon`); the package finds
Qt (Widgets, DBus, Network) and xcb itself, so a plug-in links `muon::muon` and gets their
include paths.

The headers a plug-in can include are a file set of `muoncore` (`CMakeLists.txt`),
installed under `include/muon/` with their relative paths (`#include "sdk/itemplugin.h"`
works in the tree and out of it). The list is the closure of what the seven built-ins
include that is not their own: `sdk/`, `widgets/{shelfwidget,itemstore}.h`,
`palette/palette.h`, `paint/{bevel,font}.h`, `media/{pulse,mpris,player,coverart}.h`,
`windows/*`, and what X's window model needs of `x11/*`, with `x11/foreignslot.h`. A header a
built-in starts to include must join the list.
The interface id is `Q_DECLARE_INTERFACE(ItemPlugin, "muon.Item/6")` in
`sdk/itemplugin.h`; a plug-in repeats the literal in its `Q_PLUGIN_METADATA`, since moc
reads no constant, and one that does not match is refused when found.

Each type is `add_item(<type> <widget sources>)`: a static library `<type>widget`
(widget, layout and painting code) that the module and that type's tests both link, and
the module `<type>.so` (`qt_add_plugin(... SHARED)`, `PREFIX ""`) made of that library and
`src/widgets/<type>plugin.cpp`, with `<type>.json` for its metadata. The `builtins` target
builds the seven; `muon`, `registry_test` and `panel_test` depend on it. Only `sound` links
KF6, which `libmuon.so` does not need.

Layout. The build tree is laid out like an install: `build/<preset>/bin` holds `muon` and
every test, `lib/libmuon.so.0`, `lib/muon/plugins/*.so`. An install is `<prefix>/bin`,
`lib` (the library), `lib/muon/plugins` (the modules), `include/muon`, `lib/cmake/muon`.
`lib` is written out, not `CMAKE_INSTALL_LIBDIR`, which gives `lib64` under `/usr` here,
because the program looks for `../lib/muon/plugins`. RPATH is the install's in the build
tree too (`CMAKE_BUILD_WITH_INSTALL_RPATH`): executables `$ORIGIN/../lib`, modules
`$ORIGIN/../..`, so nothing needs `LD_LIBRARY_PATH`.

The catalog (`src/widgets/catalog.cpp`). `Catalog` is a value: `Catalog(directories)` lists
each directory's `*.so` by name with a `QPluginLoader` and reads the metadata (`metaData()`,
which parses the file's ELF note without `dlopen`). A plug-in is refused with one
`qWarning` naming the file and the reason, and its type is not listed, when Qt gives no
metadata or an error (another Qt: Qt keeps the metadata and gives the reason as the
loader's error, so the check is that the error is the one a new loader has), when its IID
is not `muon.Item/6`, or when it has no `id`. The first plug-in of an `id` wins, silently.
The same directory twice (`~/.local` is both) is read once. Types are sorted by the built-ins'
order and then by id. Group, the program's own type (`groupType`, `config.h`), is in every
catalog from the start, first, as Photon's New Item list puts its containers first: an
`ItemType` with no loader, named "Group", described with the owner's sentence from items.md (`A
group holds items in a column or a row.`), with `icons/settings/big/group.png` and
`tree/group.png`, fitting `side` and `horizontal`, not single. `offered` lists it without loading anything, so a
plug-in of id `group` loses to it, and `create` gives null for it with one warning, `group: made
by the shelf, not a plug-in` (so `muon --only group` ends with 1); `Lineup::make` makes a group
itself, since a group needs the lineup's palette, catalog, config, `create` and window places
(Groups, below). `Catalog` owns the loaders and answers `types()`, `offered(services)`,
`name(id)` and `create(type, context)`. The program makes one in `main()` from
`pluginDirectories()`, `<program's dir>/../lib/muon/plugins` and `~/.local/lib/muon/plugins`
in that order, and hands it by const reference to `Shelves`, `renderPanel` and the functions
of `main.cpp`, and by reference to the settings window, the one that adds to it; the names are
read once, with no static. `Shelves`, `Panel` and its `Lineup` keep it; the panel gives it out as
`Panel::catalog()` for a type's name and description. An item's own name is `Lineup::name(key)`,
which `Panel::name(key)` gives: the `name` the config holds
for the item, else its type's name from the catalog (the type being `Config::typeOf(key)`, so a
second clock is "Clock" and not "clock2"). Both refer to the `Config` of `Shelves` and read
it each time, so they hold no copy of a name; the settings window asks
`Panel::name()`, and a pop-out has its title from it, which
`Panel::retitle(key)` sets again after a rename and announces with `renamed(key)`, as the
tree follows it.
`unavailable()` and `create()` need the plug-in's code, so `offered` loads every module at
start; the name is from the metadata alone. An id with no plug-in, or a plug-in that will
not load, makes `create` warn and give null, as for any item that cannot run, so the panel
keeps its place and settings.

`render` (`--render`, `panel_test`) is not linked to any item: it makes the panel through
the `Catalog` it is given and gives each item, by its type, its canned data through setters
called by name, `QMetaObject::invokeMethod(widget, "setTime", ...)`, so `Clock::setTime`,
`Tasks::setClients`, `WorldView::setWorld`, `Media::setPlayers` and `setArt`, and
`Sound::setSinks` are `Q_INVOKABLE`. A `qobject_cast` to the class would need the class
linked into the program as well as the module, so two copies of it (see To check).

Tested in `tests/registry_test.cpp`, which makes a `Catalog` of the build tree's plug-in
directory alone (`tests/plugindir.h`; the tests never read `~/.local`) and, with `tests/oldiid.cpp` (a module of
`muon.Item/0`, built into `lib/muon/refused` so the program never meets it), checks that
a plug-in of another interface is refused with one warning and that the first of an id
wins. `panel_test` renders through the modules of that directory and compares the golden.

### Verified, 2026-11-25

- `ctest --preset dev` (ASan, UBSan) and `--preset release`: 33 of 33; `tests/golden`
  unchanged, and no test reads `~/.local`. `muon --render` from `build/dev/bin` is byte-identical to `panel.png`.
- `cmake --install` of the release build into a fresh prefix, `bin/muon --render x.png
  --palette tests/golden/palette.ini` run from another directory with no `LD_LIBRARY_PATH`:
  identical to `panel.png`; `ldd` gives `libmuon.so.0` from `<prefix>/lib` for `muon` and for
  each module (`<prefix>/lib/muon/plugins/../../libmuon.so.0`). Moving the plug-in
  directory away gives `no widget called clock` and a different picture, so the render does
  come from the modules. (Run in a directory under the worktree: the session's `/tmp` is
  `noexec`, which refuses both the program and `dlopen`.)
- An out-of-tree plug-in (a `ShelfWidget` drawing `paint::raised` and a word, its JSON,
  `find_package(muon)` with `CMAKE_PREFIX_PATH` at the prefix, `qt_add_plugin(... SHARED)`)
  built against the installed headers alone and, copied into `<prefix>/lib/muon/plugins`,
  appeared in `offeredWidgets` after the built-ins, named by `widgetName`, and painted.
- Refusals, each one warning with the program still rendering the same picture: the
  plug-in rebuilt with `"muon.Item/0"` (`built for muon.Item/0, not muon.Item/1`); a copy of
  a plug-in with the minor version in its ELF note raised to 12 (`uses incompatible Qt
  library. (6.12.0) [release]`); a text file named `junk.so` (`not a valid ELF object`).
- `LD_DEBUG=files` on `registry_test`: reading the metadata and the refusal do not
  `dlopen` the modules; creating an item does.
- The dev build, run on an `Xvfb` for 6 s, loads every module, makes the panel and
  reports no sanitizer error (the warnings are the missing fvwm and sound server).

## The item page

Built (14.2, 16.3a): `src/settings/itempage.cpp`, the page of every item node under a shelf,
which `ShelfNodes::fill` makes for each placed item, with or without a
widget that can run. Top to bottom: `ItemHeader` (`src/settings/itemheader.cpp`: `Name:` with its
field, `Type: <type's name>`, the type's large icon from `Catalog::icon` and its description, with
a black divider under it when the page below has no `Section` strips); then
`ShelfWidget::settingsPage()` where the plug-in has one (the page becomes the item page's child,
so deleting the node's page deletes it too), in margins of Photon's unless it is a `Section` or
`Sections`; then a rule and `Remove`. The header can show the name read-only, through
`ItemHeader::name()`, for the nodes whose names are fixed. Typing in the name goes at once to
`Config::setName`, `Shelves::save` and `Panel::retitle`; an emptied field, or the type's own name
typed in, keeps no name, and the field takes the displayed name when editing ends (`editName` in
`itemheader.h`, which a shelf's page shares). The `Window`
box is gone: Pop out and Dock are in the item's menu (`Panel::showMenu`), which shows one of them
by whether the item is in a window. Built (14.3): `Remove` sits at the bottom of every item's
page, also of one that cannot run, and calls `Panel::remove`, so the item's settings stay in the
config; the tree falls back to its Shelf node. Tested in `tests/settingswindow_test.cpp`.

The rule and its buttons are `PageFooter` (`src/settings/pagefooter.cpp`), a widget that paints
its own rule and takes buttons from the right, in the order added. The Palette's Presets, History
and Exports pages end in one too, laid out by `layOutFooted`: the list in the plain margins and 5
rows above the rule, the footer under it. Generate has no footer; it is two sections.

## The tree edits the shelf

Built (14.3), in `ShelfNodes` (`src/settings/shelfnodes.cpp`) and `NewItemPage`.

- Each panel has a node with its `ShelfPage`, last under the Workspace in the shelves' order,
  and its items' nodes under it. The node shows `ShelfConfig::name`, or `Shelf`; the page is the
  header, its name editable, over `LayoutPage`. A shelf whose panel a `load` keeps has its node
  and page still, so both take the name again on `Shelves::loaded`, or Cancel would leave the
  typed one. `ShelfNodes` makes the Shelf nodes again on
  `Shelves::shelvesChanged` (a panel made, deleted or moved) and the item nodes on a panel's
  `widgetsChanged`; the selection is kept by panel and key.
- `Panel::put` and `Panel::remove` emit `arranged`, which `Shelves` answers by writing the
  order, every placed group's items (`Config::setGroups`, which clears the list of
  a group no longer placed) and `poppedOut` to `config.toml`. So the tree, a drop and Remove save
  in one place. `arrange()` announces only `widgetsChanged`.
- `Shelves::add(edge)` puts an empty `ShelfConfig` on a free edge; `remove(edge)` takes a shelf's
  table and panel, its popped-out windows with it, and writes the other panels' arrangement, which
  drops its keys from `poppedOut` and clears its groups' lists, as removing an item does. The last
  shelf stays. Neither arranges the panels that stay, so their widgets are not made again.
- A panel that `load()` or `remove()` deletes lives until `shelvesChanged` has returned, so that
  the tree can let go of it. Its pages live longer, until `deleteLater` takes them: `LayoutPage` holds its
  panel in a `QPointer` and does nothing once `Shelves` no longer has it, since a late
  `spacing` or palette signal would else put the deleted shelf back in the config.
- Dragging: `QAbstractItemView::InternalMove` with item flags, no subclass of the tree. `QTreeWidgetItem`s
  take both drag and drop by default, so `addNode` clears both; each Shelf node gets drop back and
  each item node drag, and the invisible root's flags are cleared, since it takes a drop between
  top-level nodes. Checked on an `Xvfb` with `xdotool` drags in a test program built with ASan
  and UBSan: a drop on an item node (not drop-enabled) lands beside it, a drop on the Shelf node
  appends, a drop on the Palette node or the empty viewport does nothing; Qt's `dropEvent` does
  `takeChild` and `insertChild` on the same `QTreeWidgetItem`s, which gives `rowsRemoved` and
  `rowsInserted` on the model and no `rowsMoved`, and the current item goes to a neighbour at
  the removal and stays there after the insert. The window answers `rowsInserted` for a node
  that has a key (only items have one, and `ShelfNodes::fill` gives a node its key after
  inserting it, so a rebuild is not a drop) with `Panel::put(key, key of the next item node)`
  and selects the node again. The same run in `muon --settings` on an `Xvfb`: the dragged item
  moved on the panel and in `config.toml`, and stayed selected.
- A drop on another shelf, whose panel's order lacks the key, is queued, since the tree is still
  dropping and the move makes the nodes again: `Shelves::moveItem(key, edge, before)`. It refuses,
  and the tree is rebuilt as it was, where the type does not fit that shelf or cannot run
  (`Lineup::put` places nothing it cannot make a widget of). An item greyed on a top or bottom
  shelf can go to a side one. The item's widget is removed from one panel, its signals blocked,
  or `keepArrangement` would clear a group's list before the second has read it, and made on the
  other; the other widgets stay. A window, the item's or one of its group's, is popped out again
  and opens where it was last. Checked with an `xdotool` drag of a group from a right to a left
  shelf on an `Xvfb`.
- A node holds its page as a member of a `QTreeWidgetItem` subclass: as item data, the
  `QWidget*` made every drag warn `QVariant::save: unable to save type 'QWidget*'`, since a drag
  writes all of a node's data out (seen in that run, gone with the subclass).
- Add, `Before` and `After`, puts a `New Item` node beside the selected item, or first or last
  with a Shelf selected. At the Workspace they add a shelf instead, `Before` on the first free
  edge in the config's order (top, left, right, bottom) and `After` on the last, and select its
  node; they are off there once all four are taken, and at every other node. The node is in the tree and not on
  the shelf; one at a time; it goes when another node is selected, queued: in the test program,
  deleting a node that sits above the one clicked, inside `currentItemChanged`, left the tree
  with no current item. A page the window deletes (a rebuild, the New Item going) is
  deleted later too; see To check.
- The New Item page (`NewItemPage`) is a list of `Shelves::fitting(edge)`, that is
  `Catalog::fitting(shelfKind(edge), offered, the types of the placed items)`, each with the plain
  plug and the type's name; the placed items are `Config::placed()`, those on every shelf and in
  groups, so a tray on one shelf or in a group keeps a second one off the list.
  A click picks the key with `Config::newKey(type, Config::placed())`: the type, else `type2`,
  `type3`, ..., the first not on the shelf at any depth and not another type's in the config (an item taken off the shelf has its key back,
  with its settings; a key the config holds for another type is skipped), writes the type with
  `Config::setType` before `Panel::put`, since `Shelves::makeItem` reads `Config::typeOf`, and selects
  the new node.
- Unavailable items (`Panel::widget(key)` null) have their node's text in the tree's own
  `QPalette::Disabled` text color, and stay selectable (seen with an item `bogus` that no
  plug-in makes, in `muon --settings` on an `Xvfb`).
- Cut off: `Lineup::relayout` takes the slots `cutOffSlots(area, rects)` (`panel/layout.h`) finds
  to end below the bottom of the layout's area, keeps their ids as `cutOff()` and emits
  `cutOffChanged` when the list changes; `Panel` passes both on. A popped-out item or one that cannot run is no docked
  slot, so is never listed. The tree shows the warning icon on those nodes, with the tooltip
  `Cut off`.
  Seen with 70 clocks in the config on a 1000 px screen: the nodes past the panel's bottom were marked, the
  others not.
- A shelf's page (`LayoutPage`) holds Placement and Spacing; the width is set only by dragging
  the shelf. It follows `Shelves::loaded`, which a config read again from disk comes through, as
  the Workspace page does, and the palette's `changed`, which recolors the Placement picture.

## Cancel and Done

Built (14.4), in `SettingsWindow` and `askToSave`.

- The footer is `Cancel` and `Done`, and both close the window, which `showSettings` keeps and
  shows again. The window takes a copy of the `Config` in `showEvent`, each time it is shown but
  not on a spontaneous show (a return from being minimized opens nothing). The palette's "as
  opened" is `PaletteEditor::saved()`, since every way of closing settles the palette.
- Changes are the config differing from the copy, or the palette unsaved. Config edits are still
  written to `config.toml` at once, so the panel and a crash see them; the window only compares.
  `[*]` in the title follows the palette's `changed` and `Shelves::changed`, which every write
  of the config emits.
- Done saves the palette only if it is unsaved (`PaletteEditor::save`, which writes a copy into
  history and runs the exports when `exportOnSave` says so; a Done with no palette change
  writes neither), takes the config as the new copy and closes. A save that fails leaves the
  window open with `Save failed` in the footer, which the next change clears. The new copy
  matters: closing compares against it, so without it a Done would ask on the close it makes.
- Cancel reverts the palette, gives the copy to `Shelves::load`, which a reload from disk
  also goes through (side, width, spacing, font, `arrange`), and writes `config.toml` with
  `save()`. `arrange` makes every widget
  again from the config, so names, types, plug-in settings and the order come back with it.
- Closing the window with changes ignores the close and asks with `askToSave(parent, save,
  discard, then)`, one `QMessageBox` of Save, Discard and Cancel: Save is Done's work, Discard
  Cancel's, Cancel leaves the window open, and `then` (the close) follows either that worked.
  A window has no Escape: it is a `QWidget`, not a `QDialog`.
- `SettingsWindow::leave(then)` is the same for quitting: `then` at once where the window is
  closed or has no changes, else after the ask. A closed window has none to ask about, as its
  copy is stale by then (the panels keep writing the config).
- The file watcher in `main.cpp` writes nothing and reads `config.toml` back: after Cancel the
  file equals `Shelves::config()`, so it does nothing. A hand edit of `config.toml` while the window is open
  does count as a change, for Cancel puts back what was there when the window opened.
- The Exports page's per-target switches are `target.ini` files, written at once, and neither
  Done nor Cancel touches them.

Verified, 2026-11-25, in `tests/settingswindow_test.cpp` and `tests/asktosave_test.cpp`
(Done, Cancel, the copy taken again, the title mark, closing and `leave` with each answer, a
failed save) and by hand: `muon --settings` on an `Xvfb` with a scratch `HOME` and
`XDG_RUNTIME_DIR`, driven with `xdotool`. A rename, a removed item and a new width were in
`config.toml` at once; Cancel gave the file and the panel back as they were (the clock and World
View in the panel, width 179) with no `palette.ini` written; Done with an edited palette wrote
`palette.ini` and one history entry; Quit with the window open and a new width asked, and Discard
put the width back and ended the program with no sanitizer report.

## Menus

Built (14.5), in `Lineup::contextMenuEvent` and `Panel::showMenu`. The panel builds the one menu,
an item's or the shelf's, and an item adds to it through `ShelfWidget::addMenuEntries(QMenu&,
QPoint at)`, `at` in the item's own coordinates, so that no item pops up a menu itself. Adding
a virtual changed the vtable plug-ins are built against, so the IID went from `muon.Item/1` to
`/2` with it (the registry test's refused plug-in stays at `/0`).

- A right click that no widget takes reaches `Lineup::contextMenuEvent`, which finds the docked
  slot whose rectangle, box included, holds the point and emits `menuRequested(id, at, global)`;
  anywhere else (the spacing, spare face) it ignores the click, which Qt passes up to
  `Panel::contextMenuEvent`, as it does one on the frame: the shelf's menu. `PopOut` emits
  `menuRequested(at, global)` for a click the widget left alone, and the lineup passes it on with
  the item's id. Checked offscreen with `QContextMenuEvent`s sent to a widget, its box's edge, the
  face below and the frame, and to a popped-out widget. A click on a group's face that no slot in
  it takes (the spacing and rules between its items) is ignored by the group's lineup and by the
  group, so Qt passes it to the lineup the group sits in, which gives the group's menu; in a
  group's window it reaches the `PopOut`. Checked in `panel_test` with `QContextMenuEvent`s sent to
  a group's lineup between its items and on one.
- An item's menu: Settings…, Pop out or Dock, Remove, a separator, the item's entries and a
  separator after them if it added any, Quit. The shelf's: Settings…, a separator, Quit. Tasks
  adds its entries only over a task, Media the sources, Sound the outputs.
- `Settings…` emits `settingsRequested(id)`, `id` empty for the shelf's, which `Shelves`
  passes on with the shelf's edge. `main.cpp` shows the window and then
  `SettingsWindow::select(edge, id)`, which selects the item's node, or the Shelf node for an
  empty `id`, and leaves the selection alone for a key with no node (an item in a group).
  `muon --settings` opens the window as it stands. `Remove` is `Panel::remove`, the item page's too, so `arranged` writes the config and
  the item's settings stay in it.
- Dock left and right are gone from the menu; the side is the shelf's page's, and
  `Panel::sideSwitched` went with the menu.
- A foreign window's own right click is its program's, the item's face round it gives the menu:
  seen with the tray, a right click inside stalonetray's window opened no menu of the panel's.
- Seen in a dev build on an `Xvfb` under `fvwm3` with `xdotool` right clicks, `config.toml`
  following each step: the clock's, a task's (Pin to Close), Media's and the separator's menus,
  and the frame's; Pop out, the same menu from the window with Dock, then Dock; Remove from a
  window; `Settings…` from a window opened on that item's node.

## Fits

`fits` names the kinds of shelf a type can be on, `side` and `horizontal` (`shelfKind`). Group,
Tasks, the clock, sound and the separator name both. An item whose type does not fit its shelf has
no widget, as one that cannot run here: it keeps its place in the order, and `Lineup::setSide`
removes or makes the widgets, in groups too, when the shelf turns. A window of one closes, its
place remembered, and does not reopen when the shelf turns back. A type the catalog does not know
counts as fitting. Tasks changes its arrangement and order on `sideChanged`.

## Rows

A lineup given `Qt::TopEdge` or `Qt::BottomEdge` is a row (`lineup_test`; the panel cannot be
put there yet). `Lineup` computes as for a column, slot rects included, and `Lineup::turned`
transposes a rect where it meets a widget, a painter or the mouse; `layout.h` knows only
columns. Padding, spacing, cut-off and shrinking therefore run along the row. A titlebar's
length there depends on the name and the font, so `retitle` and `setWorkspaceFont` lay out again.

A window always holds a column (`lineupwindows.cpp`). An item leaving a row is given
`Qt::RightEdge` and the shelf's side again when it docks; a change of the shelf's side gives a
windowed item a side edge too. The window is as wide as the item was, at most 160
(`sideShelfWidth`), and first opens above a bottom shelf or below a top one.

## Groups

Built (20.4): `src/panel/group.{h,cpp}`. A `Group` is a `ShelfWidget` whose `id()` is
`groupType`, holding a `Lineup` of its own that fills it (`resizeEvent`), with no box
(`wantsBox` false). Its length for a thickness is its lineup's (`Lineup::naturalLength` and
`minimumLength`, from the same `Lineup::line(thickness)` that `relayout` lays out); it wants
spare length when a docked item in it that shows does; `setSide`, `paletteChanged`,
`paletteSettled` and the workspace font (`workspaceFontChanged`) go down to its lineup.

- `Lineup::make` makes a group for the type `group` (`makeGroup`): the inner lineup takes the
  outer one's side, spacing and font, keeps no room at its ends (`m_endRoom`), and is filled from
  `Config::groupItems`, groups in it made the same way. Its `arranged`, `widgetsChanged`,
  `paddingChanged`, `collapsedChanged` and `menuRequested` are connected to the outer lineup's
  signals, so `Panel` hears every depth through its own lineup. Nested cut-offs are not passed
  on: a group gets at least its minimum height, so nothing in it runs past its end, and a group
  that runs past the shelf's is listed itself.
- Room at a lineup's ends is the shelf's. The group's slot keeps the shelf's spacing above and
  below it in the outer lineup, like any slot that wants spacing, and its own lineup has none at
  its ends, so a group's titlebar (its slot's, painted by the outer lineup) sits directly above
  its first item's box, as an item's titlebar sits above its own. Between a group's items: the
  shelf's spacing, a rule above 0 (`setSpacing` passes down). At spacing 2, a group of two items
  40 tall is 42 + 7 + 42 = 91 (the rule is 3 rows) and its first item starts 22 rows down the
  shelf, as a titled item's does (`panel_test`).
- Length changes go up through `Lineup::lengthChanged`, which `reflow()` emits after a change to
  the slots (an item's `lengthChanged`, put, remove, padding, titlebar, collapse, pop-out, dock,
  a widget made); the group passes it on as its own `lengthChanged`, which the lineup it sits in,
  or its window, follows. `relayout()` alone emits nothing, so one layout never starts another.
- Qt holds a hidden widget's resize event until the widget is shown, and `Shelves` arranges a
  panel before showing it, so a group's `resizeEvent` comes too late for an item in it that pops
  out at start: the inner lineup still had Qt's default size for a child (100 by 30), and the
  item came out 100 px wide in its window instead of its place's 192. So `Lineup::place` sets
  the inner lineup's geometry and lays it out itself, and `liftAll` lifts depth-first after the
  layout, a group before the items in it. `panel_test`'s
  `anItemInAGroupOpensItsWindowAsWideAsItsPlace` fails with that taken out.
- The calls that name an item reach one in a group through `Lineup::holder(id)`, the lineup that
  holds `id`, or the shelf's where none does, whose calls ignore an unknown id: `Panel::widget`,
  `setPadding`, `setTitlebar`, `setCollapsed`, `popOut`, `dock`, `remove` and `retitle`. A new
  item put before one in a group goes into that group; a placed item moves within the lineup
  that holds it, since moving into or out of a group is the tree's (20.5). `Panel::order()` is
  the shelf's own items, `keys()` every item depth-first with each group's after it,
  `poppedOut()` in that order, and `groups()` each placed group's items.
- Removing a group deletes its widget, which takes its lineup, the items docked in it and the
  windows of those popped out (their `PopOut`s are the inner slots'). Checked with `QPointer`s
  in `panel_test` under ASan, with no leak reported.
- A group pops out with everything in it: its window holds the group, whose items stay docked
  in it; an item in it can still pop out on its own, from the window too, and docks back into
  the group wherever the group is. The titlebar is the slot's, so a window has none.
- A lineup sees a group in a slot through `Group::lineupOf(widget)`, a `qobject_cast`. The
  lineup's walks into its groups (`keys`, `poppedOut`, `groups`, `holder`, `makeGroup`,
  `liftAll`) are defined in `group.cpp`, the making and removing of widgets in
  `lineupwidgets.cpp` and the windows in `lineupwindows.cpp`.

## Browse…

Built (16.8b), `Catalog::add(file, linkDirectory)`, `linkPlugin(file, directory)` and
`ShelfNodes::browse`. The constructor reads each directory's files through the same `add`,
so a file is checked one way whether the directory or Browse… gives it: the refusals above, one
warning, and the first of an id wins (a file whose id is in the catalog gives that type and
changes nothing). Browse… on the New Item page opens a file dialog for `*.so`; the window calls
`add(file, <the user's directory>)`, the last of `pluginDirectories()`.

A new type is linked before it is added, so that the item is there at the next start without a
line of config: a symbolic link of the file's own name in `~/.local/lib/muon/plugins`, made with
the directory if need be, to the path as chosen. It is a link and not a copy so that a rebuilt
plug-in is the one loaded. `linkPlugin` is true where a link to the file is there afterwards or
the file is itself in the directory, and false, with one warning and nothing added, where
anything else of that name is there, a dangling link included. A link is never replaced.

After `add` the window asks the catalog again which types can run (`Shelves::setOffered`) and
places the type only if `Shelves::fitting()` lists it, as a click on a listed type does. A single
type that is placed already, or one that cannot run here, gives `<id>: cannot be added here`;
the type is in the catalog and, if new, linked. `setOffered` makes the items that could not run
(the module was missing), so those of the new type run at once; where it made one, the nodes are
made again and the New Item goes with them, which is why `browse` takes the key it goes before
first. Tested in `tests/panel_test.cpp` (`aWidgetThatCouldNotRunIsMadeOnceItCan`).

Tested in `tests/registry_test.cpp` (`add` and `linkPlugin` in temporary directories) and
`tests/settingswindow_test.cpp` (a known type, a refused file, a placed single type; no test
links into `~/.local`, since only a new id links and the window test's file is a known one).
Seen, 2026-11-25: a copy of the dev build tree under the worktree (`/tmp` is noexec) without
`sound.so`, run with a scratch `HOME` on an `Xvfb`; Browse…, the file typed into Qt's dialog
and Return gave `$HOME/.local/lib/muon/plugins/sound.so` as a symbolic link to the chosen path,
and a Sound item placed after the selected one, written to `config.toml` as type `sound`.

## To check

- That a right click inside FvwmPager opens no menu of the panel's, as with the tray. Reasoned,
  not run.
- Why the settings window deletes pages later: a click on a type or on Remove makes the window
  rebuild the pages from inside the page's own signal, and `QAbstractItemView::mouseReleaseEvent`
  reads its own members after emitting `clicked`. Reasoned from Qt's source, not run with an
  immediate delete.
- Why `render` sets canned data by name: with a copy of a class in the program and another in
  its module, `qobject_cast` would compare the program's meta object and fail, and ASan's
  ODR check would object to the doubled globals. Reasoned, not run.
- A plug-in author writes `CMAKE_AUTOMOC ON` and the IID literal; no CMake helper does it.
