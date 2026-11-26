# Settings window

> [!IMPORTANT] See [QNX reference screenshots](./qnx-reference.md) for styling.

Opened from a shelf's or an item's menu, by `jian --settings`, or from the
launcher. A tree on the left, the selected node's page on the right, Cancel and
Done along the bottom.

## Tree

```
All Shelves
└─ Workspace  DP-1
   └─ Shelf  left
      ├─ Clock
      ├─ World View
      ├─ Tasks
      ├─ Separator
      ├─ Music            (a group)
      │  ├─ Media
      │  └─ Sound
      └─ Tray
Palette
├─ From image
├─ Presets
├─ History
└─ Exports
```

Widget order in panel decided by tree order. Items can be reordered and nested
by dragging in tree.

### Adding plugins

Insert at selected node with the buttons under the tree:

> `Add Plug-In: [ Before ] [ After ] `

Its page lists the types that fit the shelf, by icon and name, with Browse… for
a plug-in anywhere; choosing one turns it into that item. Remove sits at the
bottom of every item's page. Unavailable items are greyed.

## Pages

Each item's page starts with a header strip:

```
| Name [Music          ]   Type: Group          |
|-----------------------------------------------| <- WHITE DIVIDER
| [icon]  description                           |
|-----------------------------------------------| <- See note #1
| Display Options    | Font Style & Size        | <- Gradient bg
|-----------------------------------------------|
| [x] Titlebar       |                          |
| [ ] Collapsed      |                          |
```

Notes:

1. Black div if no options below it, otherwise division created by section
   titles

## Cancel and Done

Changes are previewed live.

**Buttons:**

- `Done`: save changes and close.
- `Cancel`: closes settings without saving changes.

Closing the window with changes asks which.

## Font group

For any text a plug-in draws:

```
+-- Time font ---------+
| Font    [Fixed    v] |
| Style   [Semibold v] |
| Quality [Plain    v] |
| Size    [14  ]       |
| +------------------+ |
| | 04:53PM          | |
| +------------------+ |
+----------------------+
```

- **Font**: Text and Fixed first, which follow the desktop's fonts, then every
  family installed.
- **Style**: the family's own faces.
- **Quality**: Desktop, Smooth, Plain.
- **Size**: points.
- A preview of the item's own text in it.

An item with several kinds of text has one Font group that follows the field in
focus, titled for it: Title font, Subtitle font.

## Icons


| Component        | Tree                                    | Large Icon                                      | Flavor text                                                                     |
| ---------------- | --------------------------------------- | ----------------------------------------------- | ------------------------------------------------------------------------------- |
| New Item         | ![[icons/bin__shelf__db.wgtp__012.png]] | ![[icons/bin__shelf__new_plugin.wgtp__000.png]] | Please choose the type of this item from the combo box.                         |
| All shelves      | ![[settings_tree_all-shelves.png]]      | ![[icons/bin__shelf__Icon.wgti__001.png]]       | This item describes your global settings.                                       |
| Shelf Set        | ![[settings_tree_shelf-set.png]]        |                                                 |                                                                                 |
| Shelf<br>        | ![[settings_tree_shelf.png]]            | ![[icons/bin__shelf__new_shelf.wgtp__000.png]]  | A shelf is a resizeable container which is attached to the edge of a workspace. |
| Group            | ![[icons/bin__shelf__db.wgtp__007.png]] | ![[icons/bin__shelf__new_group.wgtp__000.png]]  |                                                                                 |
| Drawer           | ![[settings_tree_drawer.png]]           | ![[icons/bin__shelf__new_drawer.wgtp__000.png]] | A drawer is a container that sticks out of its parent container.                |
| Plugin (generic) | ![[settings_tree_plugin.png]]           | ![[icons/bin__shelf__new_plugin.wgtp__000.png]] | This item type is a plugin. A shelf plug-in adds functionality to your shelf.   |
| Separator        | ![[icons/bin__shelf__db.wgtp__011.png]] | ![[icons/bin__shelf__new_sep.wgtp__000.png]]    | A separator takes up unused space.                                              |
| World View       | ![[settings_tree_plugin.png]]           | ![[icons/bin__shelf__new_world.wgtp__000.png]]  |                                                                                 |
| Media            | ![[settings_tree_plugin.png]]           | ![[icons/bin__phplay__Icon.wgti__000.png]]      | This item type is a plugin. A shelf plug-in adds functionality to your shelf.   |
