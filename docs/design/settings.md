# Settings window

Draft. Modelled on Photon's shelf configuration.

Opened from a shelf's or an item's menu, by `jian --settings`, or from the
launcher. A tree on the left, the selected node's page on the right, Cancel
and Done along the bottom.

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

**Open**: the top level, Palette beside All Shelves. To revisit.

The tree is the order. Dragging a node moves it, into and out of groups too.
Under the tree, Add: Before and After put a New Item beside the selected
node. Its page lists the types that fit the shelf, by icon and name, with
Browse… for a plug-in anywhere; choosing one turns it into that item. Remove
sits at the bottom of every item's page. Unavailable items are greyed; items
cut off the end of a shelf are marked.

This replaces edit mode: nothing about a shelf's contents is changed by
dragging on the shelf itself.

## Pages

Each item's page starts with a header strip:

```
Name [Music          ]   Type: Group
[icon]  description
[x] Titlebar   [ ] Collapsed   [ ] Window
```

Under it, the plug-in's titled groups, in two columns where there are two.
A workspace's page chooses its monitor. A shelf's page holds its edge,
thickness, spacing, standard increments, open, auto-show and collapsed mode.

## Cancel and Done

Every change shows at once. Done keeps them all; Cancel puts the config and
the palette back as they were when the window opened. Closing the window
with changes asks which.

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

- **Font**: Text and Fixed first, which follow the desktop's fonts, then
  every family installed.
- **Style**: the family's own faces.
- **Quality**: Desktop, Smooth, Plain.
- **Size**: points.
- A preview of the item's own text in it.

An item with several kinds of text has one Font group that follows the field
in focus, titled for it: Time font, Date font.
