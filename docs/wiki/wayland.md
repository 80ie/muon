# Wayland

Facts for the plan in `docs/ledger/wayland.md`. "Source" means read in the project's code on
2026-12-27, and "run" tried without a screen in labwc 0.20.2 that day and in KWin 6.8.4 the next,
with input from a virtual pointer. `testing.md` has both rigs.

## What works

The shelf docks, resizes and closes by its ridge, and has its menus, windows and settings. In KWin
every item runs whole. In labwc there is no window model yet, so World View and Tasks say they
cannot run, and the tray needs a watcher that labwc does not bring. The dropper cannot read the
screen. A compositor
tells no window's place to itself, so a pop-out opens where the compositor likes and the config
keeps 0, 0 for it.

## What compositors offer

wayland.app's tables, 2026-12-27, with the version it tested.

| | docking: layer-shell | windows: wlr-foreign-toplevel | pages: ext-workspace |
|---|---|---|---|
| labwc 0.20.2 | yes | yes | yes |
| Hyprland 0.57, niri 26.04 | yes | yes | yes |
| sway 1.11, Wayfire 0.9, river 0.5 | yes | yes | no |
| KWin 6.7 | yes | no | no |
| COSMIC 1.11 | yes | no | yes |
| Mutter 51 (GNOME), Weston 15 | no | no | no |

- KWin has `org_kde_plasma_window_management` instead, with each window's geometry, desktops, icon
  and stacking: all that the X model has. The protocol's text says regular clients must not use it,
  yet KWin gives it to any that is not sandboxed (run: no `X-KDE-Wayland-Interfaces` was needed).
- No protocol but KWin's says where a window is, or which page it is on.

## KWin's windows (run, 6.8.4)

`KWinWindowModel` reads them through KWayland, KDE's own client library, whose `PlasmaWindow` keeps
the state and fetches the icons.

- A virtual desktop is a page, row by row. A window's place is given within its desktop, so World
  View has it moved to that page. A pinned window is on every page, where fvwm has it on the one in
  view alone.
- `PlasmaVirtualDesktop::isActive()` is wrong at the start: KWin comes up on the desktop it was left
  on and calls the first one active until the next change. What is entered on the output is right,
  and is in the protocol since 6.7; hence KWayland 6.7 and an RPM built on Fedora 43 (42 has 6.6).
- No request sets a window's place. Dragged within World View it goes to the other page and lies
  there as it did before; dragged within its page it stays.
- `requestMove` has the window follow the pointer though the button went down on the shelf, held by
  its middle. A window of another page has to enter the one in view first.
- Leaving its last desktop puts a window on every one, which is how it is pinned.
- A minimized window keeps its place in the stacking.
- muon's own settings and pop-outs are in the list, and so in Tasks. On X they are left out, since
  the model cannot select events on Qt's windows. The shelves ask to be skipped by themselves.
- Activating a window goes to its desktop.

## The tray (run, with Plasma 6.8.4's watcher)

Programs keep their icons as `org.kde.StatusNotifierItem` objects on the session bus and give them to
`org.kde.StatusNotifierWatcher`, which in Plasma is a module of kded. `StatusItems` is a host: it
takes a name that starts with `org.kde.StatusNotifierHost-`, which is how the watcher tells one,
lists what is there and follows the signals. `StatusTray` draws it. muon runs no watcher of its own,
so where the desktop has none the tray stays empty.

- An item is listed as its bus name and path in one. The name may be a unique or a well-known one,
  and signals come from the unique one. QtDBus gives no sender with a reply, so it is asked for.
- Every signal says only that something is new. The item is read again as a whole.
- `Passive` items are left out, as in Plasma's own row.
- An icon is looked for in the item's `IconThemePath`, then in the theme, then in its pixels.
- KWin raises a program's window only with an activation token of the click, so each click hands
  over one first. With it both a click and an entry of the menu bring the window up, focused.
- Ayatana's items have no `Activate` and answer `UnknownMethod`: the menu opens instead.
- KDE's library names `/NO_DBUSMENU` as the menu where there is none, and is asked for its own.
- The menu comes through libdbusmenu-lxqt, read when it is opened and gone when it closes. The
  library waits for the program in a nested event loop, 3 s for `AboutToShow` and 4 s for the layout.
- `DBusMenuImporter::createMenu` has to be called, not replaced: the library keeps events off a menu
  while it refills it only if it made the menu itself.

## labwc 0.20.2 (source)

- `output_enter` and `output_leave` follow the window's geometry alone (`view_update_outputs`).
  Changing page or moving a window to another page sends nothing.
- Activating a window goes to its page first, then focuses it (`desktop_focus_view_internal`), so
  the focused window is on the active page once a burst of events settles. `SendToDesktop` with
  `follow=no` tells a client nothing, nor does `ToggleOmnipresent`.
- ext-workspace: one group for every output, names only. No coordinates and no ids are sent, and
  activate is the only request taken. Order is the config's.
- No request pins a window or moves it to a page.
- It has `ext_foreign_toplevel_image_capture_source_manager_v1`, so a window can be captured, but
  through the ext list's handles. Nothing links those to the wlr list's; app id and title would
  have to match them.
- Within a layer, surfaces with an exclusive zone are arranged in the order they were made.

Waybar has the same gap and fills it the same way: its manual says a window's workspace is learned
when it is activated.

## layer-shell-qt (source)

`LayerShellQt::Window::get()` makes one `QWindow` a layer surface and leaves the program's others
ordinary, without `Shell::useLayerShell()`. It must come before the first show. Anchors, margins,
zone and size can change while shown, but its setters only send the request: the compositor takes
it with the surface's next commit, which comes with the next frame Qt draws. The surface that keeps
a shelf's room draws nothing of its own, so a shelf that was closed or resized kept its old room
until `LayerDock` asked for a frame (run in labwc 0.20.3, `tests/layerdock_test.cpp`). With a
`desiredSize` set, `QWindow::resize` no longer sizes the surface.

## Docking (run)

`LayerDock` does it, beside `DockHints`, which does it on X; each is idle on the other's platform.

- A shelf anchored to the top left with a zone of -1 lies exactly where its margins say, over what
  others reserve. A transparent surface of 1x1 anchored to the edge, with the shelf's thickness
  for its zone, keeps its room. Three shelves meeting at the corners lay right whatever order they
  were made in, and a maximized window filled exactly the room between them.
- A pointer event's global position is its local one: a surface does not know where it is. A menu
  popped up there lands right, as its position is taken from the parent's corner. KWin moves it out
  of the room that shelves keep: beside an open shelf, and over one that is out (KWin 6.7.6).
- So dragging the ridge of a right or bottom shelf measures from a corner that moves with it.
  Taking the thickness of the moment, not the one at the press, follows the pointer; at 1000 events
  a second it ended within 2 px, without running away.
- Beside Plasma's own panel the shelf keeps its place and lies over that panel's end, as it goes by
  its margins alone. Windows keep clear of both.
- A shelf that hides keeps the room of its ridge and grows over the windows in the overlay layer,
  so that it lies over the other shelves too, whose order in the top layer no request changes. On X
  it is raised.
- The RPMs of 0.4.0 and 0.5.0 in KWin 6.7.6, a maximized window beside a left shelf (2026-12-28):
  closed by a drag, 0.4.0 left the window 160 px in, and 0.5.0 lets it have all but the ridge. The
  window kept its size while the shelf was out. In 0.5.1's, a pick of `Auto Hide` gives up the room
  at once, and the shelf goes unless the pointer is back on it in 250 ms. Not tried beside Plasma's
  own panel.
- Once the pointer has left the surface, `QCursor::pos()` stays where it left.
- Tooltips show only with `Qt::WA_AlwaysShowToolTips`, as on X: the shelf is never the active window.
- At a scale of 1.25 Qt draws at 1.25 and nothing is resampled.
- With `QT_SCALE_FACTOR` Qt's units are no longer the compositor's, in which layer-shell and KWin's
  window list speak: at 2 the shelf lay in mid-screen, a quarter of its size. So `scale` in the
  config counts on X alone. A `QT_SCALE_FACTOR` in the environment still does this.
- A layer surface stays with the output it was made on. labwc keeps it there, unseen and without a
  word, when the output is turned off, and dismisses it when the output is unplugged, on which
  layer-shell-qt closes the window unless told not to. So the shelf is hidden and shown again, which
  makes a new surface, whenever the primary screen is another.
- Qt tells the screens that stay nothing of a screen that goes, though their `virtualGeometry()`
  changes. The model follows `screenAdded` and `screenRemoved` for it.
- With every output off, as with a laptop's lid shut, Qt has a placeholder screen of no size. A
  shelf laid on it asks for a negative size, a protocol error that ends the program.

## To check

- That the page and focus events of one switch arrive within the model's 5 ms.
