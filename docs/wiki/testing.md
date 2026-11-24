# Testing

Build and test commands are in AGENTS.md.

- `jian --render out.png [--palette file.ini]` draws the default layout
  offscreen with canned data: a fixed time (2026-11-13 09:41), fixed fonts
  (Linux Libertine, Linux Libertine Mono O), a 1600x900 screen, foreign slots
  as empty wells. `tests/golden/panel.png` is compared exactly; redraw it
  when a change is meant to change the picture.
- `jian --render-sheet out.png` draws every painter and the ramp.
- `jian --only <widget>` runs one widget as a plain window, as tall as it
  asks.
- `jian --trace-x` logs X events and task repaints with their times.
- `fvwm-rig` (in `~/.fvwm/bin`) runs fvwm3 on Xvfb, for anything that needs a
  window manager: struts, embedding, page-switch timing.
- Qt Test for pure logic: layout, palette derivation and files, export
  substitution, task ordering and overflow, `_NET_WM_ICON` decoding,
  formats.
