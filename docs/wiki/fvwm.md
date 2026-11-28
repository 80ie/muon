# fvwm

jian talks to fvwm only through World View: `GotoPage` when a cell is pressed,
and the pager module behind its setting (foreign-windows.md). Verified in
`fvwm-rig`, fvwm3 1.1.5, 1600x900.

## Struts

jian types its window `_NET_WM_WINDOW_TYPE_DOCK` and sets
`_NET_WM_STRUT_PARTIAL` and `_NET_WM_STRUT`. fvwm3 honors them and follows
changes live: a window maximized after each change spanned x 0 to 1439 with
the shelf 160 wide, 0 to 1359 at 240, 200 to 1599 with the shelf on the
left. A window maximized before a change keeps its size until maximized
again. fvwm3 leaves `_NET_WORKAREA` at the full screen. So `config` needs no
`EwmhBaseStruts`.

## Styles in `~/.fvwm/config`

```
Style jian !Title, !Handles, BorderWidth 0, Layer 5, EWMHIgnoreStackingOrderHints
Style JianWorldView !Title, !Handles, BorderWidth 0, HandleWidth 0, \
    Sticky, WindowListSkip, CirculateSkip, NeverFocus, !Iconifiable
```

- fvwm makes a dock sticky but gives it a title, and `config` sets
  `Style * NoDecorHint`, which ignores Qt's frameless hint.
- fvwm puts docks in layer 6 with the dialogs and picture-in-picture windows
  `config` raises there. Layer 5 keeps the shelf under them, and takes only
  with stacking hints ignored.
- The second line keeps the pager from showing as an ordinary window before
  its slot takes it.
- `Style` matches with case. Popped-out windows are class `Jian`, so
  `Style jian` leaves them alone; with class `jian` they lost their titles.

## Color selector windows

`Style jian` hits any jian window whose class was not replaced, and fvwm3 leaves a
transient undecorated by default unless a style says `DecorateTransient`. Before
the fix, `xprop` in `fvwm-rig` showed the selector as `WM_CLASS` `jian`/`jian`,
`WM_TRANSIENT_FOR` the settings window, and window types Dialog and Normal; it
had no title or border. The selector is now a `Qt::Window`, shown non-modally,
with `WM_CLASS` `<applicationName>-color`/`Jian` set before it maps. On
2026-11-27 `xprop` showed `jian-color`/`Jian`, no `WM_TRANSIENT_FOR`, and Normal
alone; fvwm drew its title and border. The settings window accepted an Edge edit
with the selector open, a second click on its well raised the same selector,
and Cancel, Escape and the titlebar's Close rejected it and restored the color.
`PalettePageTest` covers the flags, one selector per well and rejection;
window-manager decoration is checked only in the rig.

## FvwmCommand

- Module configuration sent at runtime behaves as if read from `config`.
- `$[infostore.*]` in a line sent at runtime expands when the line runs, as
  in a file read with `Read`; the note in `~/.fvwm/AGENTS.md` saying
  otherwise is wrong for infostore. jian sends no `$[...]`.
