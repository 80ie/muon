# Order of work

Each step is its own commits, the tree green after each. Steps marked done
go once the next is under way. Steps 1 to 19 (Photon as the default theme,
the plug-in interface, the settings tree, Palette settings, Generation) and
groups, titlebars and collapsing are done; `git log -- docs/ledger/order.md` has them.

20. **Taskbar: a second shelf, along the bottom or the top**, as
    `docs/design/shelves.md` and `plugins/tasks.md` have it, with the resize by
    standard increments. Photon's rows, sizes and pixels are in
    `photon-look.md`. In steps, each green:
    1. `config.toml` holds a shelf per edge, `[shelf.left]`; the old `[shelf]`
       still reads. Each keeps a `width` for the sides and a `height` for the
       top and bottom, as Photon's `size` does. `scale` is the workspace's.
    2. A `Panel` for each shelf, and one owner of them all that keeps the config:
       top and bottom fit between the sides. The tree has a node for each.
    3. An item gives a length for a thickness on either axis, and `Lineup` lays
       out along the shelf. Nothing changes on screen.
    4. The top and bottom edges: struts, ridge, separator, rules, titlebars,
       groups in a row, the Placement picture. An item that does not fit there
       (Media, World View, Tray) keeps its place, greyed.
    5. Tasks in a row: Photon's buttons in as many rows as fit, pinned tiles
       first.
    6. Clock and Sound in a row.
    7. A shelf is added from the Workspace node, named, and removed; an item
       can be dragged to another shelf.
    8. Resize by Standard Increments, per shelf: 26 px, which is a tray slot on
       a side and a row of tasks along the bottom.
21. **The tree nests**, the last of groups: a group's node holds its items' nodes;
    a drag moves an item into or out of a group (`Panel::put` moves a placed item
    only within the column holding it); Before and After add beside an item
    inside one. Cut-offs inside a group show on its items' nodes.
22. Drawers and flyouts.
23. Shelf sets with their monitor and palette.
24. Closing a shelf, auto-show; their options on the shelf's page.
25. Collapsed mode.
