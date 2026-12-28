# Wayland

Facts for the plan in `docs/ledger/wayland.md`. None of it is built. Nothing here was run
against labwc or KWin yet: "source" means read in the project's code on 2026-12-27.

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

## To check

In labwc, nested or headless:

- Menus and tooltips from a layer surface.
- Shelves that meet at a corner: a zone of -1 with margins for the shelf, and a separate empty
  surface to reserve its room, would not depend on the order they were made in.
- Dragging the ridge, where Qt's global positions mean little.
- Sharpness at a scale of 1.25.
- That the page and focus events of one switch arrive within the model's 5 ms.

In KWin: whether an unprivileged program may bind the window list beside Plasma's own panel.
