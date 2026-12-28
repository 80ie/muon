# Wayland

Agreed 2026-12-27. Facts are in `docs/wiki/wayland.md`. The laptop runs KDE
(decided 2026-12-27), so labwc's model waits until someone asks for it.

## Shape

One seam. Tasks and World View draw plain values (`Client`, `World`) and ask for a handful of
actions. The abstract `WindowModel` gives both, and each desktop gets one implementation. No layer
over everything, no `if (wayland)` in a widget.

- `src/windows/`: `Client`, `World`, icons by app id, abstract `WindowModel`. No xcb, no Wayland.
- `src/x11/`: the only place that includes xcb. Today's model, `ForeignSlot`, the dock hints.
- `src/wayland/`: the only place that includes Wayland. KWin's model and the dock
  through layer-shell-qt.
- Items that are X's by nature, stalonetray and FvwmPager, take the X model and are not offered
  elsewhere.

## Order

1. Done: X only, behavior as it was. FvwmPager has a file of its own, `WindowModel` is abstract
   with X's in `src/x11/`, and nothing outside `src/x11/` includes xcb.
2. Done: the shelf docks through layer-shell (`src/wayland/layerdock.*`), in labwc and KWin.
3. Done: KWin's model (`src/wayland/kwinwindowmodel.*`), Tasks and World View whole.
4. Done: the tray on Wayland (`src/tray/`, `src/wayland/statustray.*`), a host for StatusNotifierItem
   with menus through dbusmenu-lxqt. stalonetray stays on X.

Waiting, for labwc and other wlroots compositors:

- A wlroots model. Tasks: list, activate, minimize, maximize, close. A window's page is the one
  that was active when it last had the focus; until then it shows on every page.
- World View: the pages the compositor reports, in its order, and the active one; a click goes
  there. No windows, and no guess at desks from the names.
- Tray: a StatusNotifierWatcher of muon's own where the desktop has none.

Left out until asked for: thumbnails, the color dropper (it needs the portal), pop-outs where they
were last (no protocol), sway's and COSMIC's own protocols, GNOME, which cannot dock a shelf.
