# Order of work

Each step is its own commits, the tree green after each. Steps marked done
go once the next is under way. Steps 1 to 19 (Photon as the default theme,
the plug-in interface, the settings tree, Palette settings, Generation) are
done; `git log -- docs/ledger/order.md` has them.

20. **Groups, titlebars (Photon's 19 px header), collapsing**, as
    `docs/design/items.md` has them. In steps, each green:
    1. Done: The column of slots (layout, boxes, rules, padding, cut-off, pop-out,
       menus) leaves `Panel` for a widget that a group can hold too. Nothing
       changes on screen.
    2. Done: A titlebar on any item: Photon's 19 px header (`photon-look.md`,
       Group header) above the item's box; a click collapses the item to it
       and opens it again. `titlebar` and `collapsed` in the item's table;
       Titlebar and Collapsed in its page's Layout. None in a popped-out window.
    3. Done: Groups in the config: a group's items listed in its table, nesting.
    4. Done: Group, an item of the program's, first in New Item; its items
       in a column under its titlebar, no box of its own; it pops out with
       everything in it. Moving a placed item into or out of a group is 5's.
    5. The tree nests: a group's node holds its items' nodes; a drag moves
       an item into or out of a group (`Panel::put` moves a placed item only
       within the column holding it); Before and After add beside an item
       inside one. Cut-offs inside a group show on its items' nodes.
21. Drawers and flyouts.
22. Shelf sets with their monitor and palette, several shelves, horizontal
    shelves (Photon's taskbar rows).
23. Closing a shelf, auto-show, standard increments of a tray slot; the
    shelf page's three options.
24. Collapsed mode.
