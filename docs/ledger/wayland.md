# Wayland

Proposed 2026-12-27, not agreed. Facts are in `docs/wiki/wayland.md`.

## Shape

One seam, where one already almost is. Tasks and World View draw plain values (`Client`, `World`)
and ask for a handful of actions. `WindowModel` becomes the abstract class that gives both, and
each desktop gets one implementation. No layer over everything, no `if (wayland)` in a widget.

- `src/windows/`: `Client`, `World`, icons by app id, abstract `WindowModel`. No xcb, no Wayland.
- `src/x11/`: the only place that includes xcb. Today's model, `ForeignSlot`, the dock hints.
- `src/wayland/`: the only place that includes Wayland. A wlroots model, later one for KWin, and
  the dock through layer-shell-qt.
- Items that are X's by nature, stalonetray and FvwmPager, take the X model and are not offered
  elsewhere.

## Order

1. Make the change easy: X only, behavior and goldens as they are, a commit each.
   1. FvwmPager out of `worldview.cpp`, which is 478 lines, into a file of its own.
   2. `requests.h` becomes methods of the model, going to a page among them; the model splits into
      the abstract class and X's.
   3. xcb out of `src/panel` and `src/widgets`; the ridge's drag measured from the shelf's edge.
   4. Pulse and Mpris no longer depend on a window list.
2. The shelf docks in labwc. Clock, Sound, Media and the settings work.
3. Tasks: list, activate, minimize, maximize, close. A window's page is the one that was active
   when it last had the focus; until then it shows on every page.
4. World View: pages and the active one, a click goes there. No windows.
5. Tray: StatusNotifierItem, drawn by muon, menus through dbusmenu-lxqt.
6. KWin's model: Tasks and World View whole, windows included.

Left out until asked for: thumbnails, the color dropper (it needs the portal), pop-outs where they
were last (no protocol), sway's and COSMIC's own protocols, GNOME, which cannot dock a shelf.
