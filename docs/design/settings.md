# Settings window

> [!IMPORTANT] See [QNX reference screenshots](./qnx-reference.md) for styling.

Opened from a shelf's or an item's menu, or by `jian --settings`. A tree on the
left, the selected node's page on the right, Cancel and Done along the bottom.

# Tree

---

```
All Shelves
└─ Workspace
   ├─ Palette
   │  ├─ Generate
   │  ├─ Presets
   │  ├─ History
   │  └─ Exports
   └─ Shelf
      ├─ Clock
      ├─ World View
      ├─ Tasks
      ├─ Separator
      ├─ Music           # (a group)
      │  ├─ Media
      │  └─ Sound
      └─ Tray
```

Widget order in panel decided by tree order. Items can be reordered and nested
by dragging in tree.

### Adding plugins

Insert at selected node with the buttons under the tree:

> `Add Plug-In: [ Before ] [ After ] `

Its page lists the types that fit the shelf, by icon and name, with Browse… for
a plug-in anywhere; choosing one turns it into that item. Remove sits at the
bottom of every item's page.

Unavailable items are greyed. An item cut off the end of the shelf gets a
warning triangle.

## Header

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

## Font group

For any text a plug-in draws:

```
+- Font Style & Size ---+
| Font    [Fixed    v]  |
| Style   [Semibold v]  |
| Quality [Plain    v]  |
| Size    [14  ]        |
| +------------------+  |
| | 04:53PM          |  |
| +------------------+  |
+-----------------------+
```

- Every control of an item's Font group starts on Default, the workspace's
  choice; picking anything else makes that part the item's own. The workspace's
  own group has no Default.
- Font: Default, Text and Fixed (the desktop's fonts), then every family
  installed.
- Style: Default, then the faces of the family in effect; a style the family
  lacks falls back to its regular.
- Quality: Default, Desktop, Smooth, Plain.
- Size: Default, then points.

An item with several kinds of text has one Font group that follows the field in
focus, titled for it: Title font, Subtitle font.

## Buttons

In a well across the bottom of the window.

- `Cancel`: closes settings without saving changes.
- `Apply`: writes changes without closing window.
- `Done`: save changes and close. Closing the window with changes asks whether
  to save, discard, or cancel closing.

# Pages

---

## Workspace

#TODO: Monitor selection.

Font Style & Size: the Font group, PrimaSans BT, Roman, Plain, 8 pt.
