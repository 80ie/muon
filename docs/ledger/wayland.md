# Wayland

Agreed 2026-12-27. Facts are in `docs/wiki/wayland.md`. labwc first; the owner may move the laptop
to KDE, and then step 6 comes before 3 and 4.

## Shape

One seam. Tasks and World View draw plain values (`Client`, `World`) and ask for a handful of
actions. The abstract `WindowModel` gives both, and each desktop gets one implementation. No layer over everything, no `if (wayland)` in a widget.

- `src/windows/`: `Client`, `World`, icons by app id, abstract `WindowModel`. No xcb, no Wayland.
- `src/x11/`: the only place that includes xcb. Today's model, `ForeignSlot`, the dock hints.
- `src/wayland/`: the only place that includes Wayland. A wlroots model, later one for KWin, and
  the dock through layer-shell-qt.
- Items that are X's by nature, stalonetray and FvwmPager, take the X model and are not offered
  elsewhere.

## Order

1. Done: X only, behavior as it was. FvwmPager has a file of its own, `WindowModel` is abstract
   with X's in `src/x11/`, and nothing outside `src/x11/` includes xcb.
2. Done: the shelf docks through layer-shell (`src/wayland/layerdock.*`), tried in labwc. Clock and
   the settings work. Not tried in KWin.
3. A wlroots model, which Sound and Media need to be there too. Tasks: list, activate, minimize,
   maximize, close. A window's page is the one that was active when it last had the focus; until
   then it shows on every page.
4. World View: the pages the compositor reports, in its order, and the active one; a click goes
   there. No windows, and no guess at desks from the names.
5. Tray: StatusNotifierItem, drawn by muon, menus through dbusmenu-lxqt. stalonetray stays on X.
6. KWin's model: Tasks and World View whole, windows included.

Left out until asked for: thumbnails, the color dropper (it needs the portal), pop-outs where they
were last (no protocol), sway's and COSMIC's own protocols, GNOME, which cannot dock a shelf.
