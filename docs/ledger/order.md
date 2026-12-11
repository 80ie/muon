# Order of work

Each step is its own commits, the tree green after each. Steps marked done
go once the next is under way. Steps 1 to 19 (Photon as the default theme,
the plug-in interface, the settings tree, Palette settings, Generation) are
done; `git log -- docs/ledger/order.md` has them.

Waiting on the owner: History's description, for its header.

20. **Groups, titlebars (Photon's 19 px header), collapsing.** Decided with
    the owner on 2026-12-10, still for the owner to put in
    `docs/design/items.md` (the second bullet replaces the Open line):

    ```
    Groups:
    - Direction follows the shelf: column on side shelves, row on horizontal ones.
    - Between a group's items: the shelf's spacing, a rule above 0.
    Name and titlebar:
    - Titlebar and Collapsed in the Layout section under Padding, on every item's page but Separator.
    - Titlebar on by default for groups, off for other items.
    - Collapsed unavailable while Titlebar is off; turning Titlebar off opens the item.
    ```

    In steps, each green:
    1. Done: The column of slots (layout, boxes, rules, padding, cut-off, pop-out,
       menus) leaves `Panel` for a widget that a group can hold too. Nothing
       changes on screen.
    2. Done: A titlebar on any item: Photon's 19 px header (`photon-look.md`,
       Group header) above the item's box; a click collapses the item to it
       and opens it again. `titlebar` and `collapsed` in the item's table;
       Titlebar and Collapsed in its page's Layout. None in a popped-out window.
    3. Done: Groups in the config: a group's items listed in its table, nesting.
    4. Group, an item of the program's: New Item lists it; its items in a
       column under its titlebar, no box of its own; it pops out with
       everything in it. Removing a group takes its items off the shelf and
       clears its list. `newKey` and `Panel`'s id calls see nested keys. A
       titlebar is stored only where it differs from the type's default, so
       a group's off is `false`. One named constant for the group type.
    5. The tree nests: a group's node holds its items' nodes; a drag moves
       an item into or out of a group; Before and After add beside an item
       inside one.
21. Drawers and flyouts.
22. Shelf sets with their monitor and palette, several shelves, horizontal
    shelves (Photon's taskbar rows).
23. Closing a shelf, auto-show, standard increments of a tray slot; the
    shelf page's three options.
24. Collapsed mode.
