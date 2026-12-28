# Order of work

Each step is its own commits, the tree green after each. Steps marked done
go once the next is under way. Steps 1 to 19 (Photon as the default theme,
the plug-in interface, the settings tree, Palette settings, Generation) and
groups, titlebars and collapsing are done; `git log -- docs/ledger/order.md` has them.

20. **Taskbar: a second shelf, along the bottom or the top**, as
    `docs/design/shelves.md` and `plugins/tasks.md` have it, with the resize by
    standard increments. Photon's rows, sizes and pixels are in
    `photon-look.md`. In steps, each green:
    1. Done: `config.toml` holds a shelf per edge, `[shelf.left]`.
    2. Done: a `Panel` for each shelf, and `Shelves`, which owns them and the
       config. The tree has a node for each.
    3. Done: an item gives a length on either axis, and `Lineup` lays out a row.
    4. Done: the top and bottom edges, under the sides or between them: struts, ridge,
       separator, rules, titlebars, groups in a row, the Placement picture. An
       item that does not fit there (Media, World View, Tray) keeps its place,
       greyed.
    5. Done: Tasks in a row, Photon's buttons in as many rows as fit, pinned
       tiles first.
    6. Done: Clock and Sound in a row.
    7. Done: a shelf is added from the Workspace node, named, and removed; an
       item can be dragged to another shelf.
    8. Done: Resize by Standard Increments, per shelf: 26 px, which is a tray
       slot on a side and a row of tasks along the bottom.
21. **The tree nests**, the last of groups: a group's node holds its items' nodes;
    a drag moves an item into or out of a group (`Panel::put` moves a placed item
    only within the column holding it); Before and After add beside an item
    inside one. Cut-offs inside a group show on its items' nodes.
22. Drawers and flyouts.
23. Shelf sets with their monitor and palette.
24. **Closing a shelf, auto-show**; their options on the shelf's page. In steps:
    1. Done: a drag to the edge closes a shelf to its ridge, and one back opens
       it. A click on the ridge does either, as does `Shelf is Open`, and the
       shelf keeps its thickness.
    2. Done: `muon --toggle <edge>`, for a keybind.
    3. Auto-show.
25. Collapsed mode.
