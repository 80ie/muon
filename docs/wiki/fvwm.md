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

## FvwmCommand

- Module configuration sent at runtime behaves as if read from `config`.
- `$[infostore.*]` in a line sent at runtime expands when the line runs, as
  in a file read with `Read`; the note in `~/.fvwm/AGENTS.md` saying
  otherwise is wrong for infostore. jian sends no `$[...]`.
