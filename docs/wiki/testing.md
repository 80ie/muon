# Testing

Build and test commands are in AGENTS.md.

- `jian --render out.png [--palette file.ini]` draws the default layout
  offscreen with canned data: a fixed time (2026-11-13 09:41), the shipped
  fonts, a 1600x900 screen, scale 1,
  foreign slots as empty wells, World View drawn from a canned 3x3 world with
  the screen on the middle page. `tests/golden/panel.png` is compared exactly; redraw it
  when a change is meant to change the picture.
- `jian --render-sheet out.png` draws every painter and the ramp.
- `jian --only <widget>` runs one widget as a plain window, as tall as it
  asks.
- `jian --trace-x` logs X events and task repaints with their times.
- `fvwm-rig` (in `~/.fvwm/bin`) runs fvwm3 on Xvfb, for anything that needs a
  window manager: struts, embedding, page-switch timing. Notes:
  - Rigs from several worktrees at once need a `FVWM_RIG_DIR` each, under
    the worktree (not `/tmp`, which is noexec), and a copy of the binary in
    `$FVWM_RIG_DIR/home/.local/bin`.
  - Start jian with `fvwm-rig cmd "Exec exec jian"`: `FVWM_IS_FVWM3` is
    only set for fvwm's children, and `fvwm-rig exec` leaves none of them.
  - `xterm` dies on a `chown` of its pty there; `xclock`, `xeyes` and
    `xmessage` (which takes focus) serve as clients. `xdotool` clicks the
    shelf.
- Qt Test for pure logic: layout, palette derivation and files, export
  substitution, task ordering and overflow, `_NET_WM_ICON` decoding,
  formats.
