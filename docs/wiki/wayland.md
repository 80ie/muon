# Wayland

Facts for the plan in `docs/ledger/wayland.md`. "Source" means read in the project's code on
2026-12-27, and "run" tried in labwc 0.20.2 on the headless backend of wlroots 0.20.2 that day,
with input from a virtual pointer and pictures by grim. Nothing was run in KWin.

## muon 0.3.0 on Wayland

Run on `weston --backend=headless` with `QT_QPA_PLATFORM=wayland`, `WAYLAND_DEBUG=1`: it starts
and does not crash, as an ordinary 160x900 `xdg_toplevel` with the app id `muon`. It docks
nowhere, and `XConnection::open()` gives nothing, so there is no window model; `Services` ties
Pulse and Mpris to that, so Sound and Media have no service either.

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

- KWin has `org_kde_plasma_window_management` instead (source, `wayland_server.cpp`). By its XML
  it gives each window's geometry, desktops, icon, stacking and on-all-desktops state: all that
  the X model has. KWin's filter refuses it only to sandboxed clients. The protocol's text says
  regular clients must not use it.
- No protocol but KWin's says where a window is, or which page it is on.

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
zone and size can change while shown. With a `desiredSize` set, `QWindow::resize` no longer sizes
the surface.

## Docking (run)

- A shelf anchored to the top left with a zone of -1 lies exactly where its margins say, over what
  others reserve. A transparent surface of 1x1 anchored to the edge, with the shelf's thickness
  for its zone, keeps its room. Three shelves meeting at the corners lay right whatever order they
  were made in, and a maximized window filled exactly the room between them.
- A pointer event's global position is its local one: a surface does not know where it is. A menu
  popped up there lands right, as its position is taken from the parent's corner.
- So dragging the ridge of a right or bottom shelf measures from a corner that moves with it.
  Taking the thickness of the moment, not the one at the press, follows the pointer; at 1000 events
  a second it ended within 2 px, without running away.
- Tooltips show only with `Qt::WA_AlwaysShowToolTips`: a layer surface without the keyboard is
  never the active window.
- At a scale of 1.25 Qt draws at 1.25 and nothing is resampled.

## To check

- That the page and focus events of one switch arrive within the model's 5 ms.
- In KWin: all of Docking, and whether an unprivileged program may bind the window list beside
  Plasma's own panel.
