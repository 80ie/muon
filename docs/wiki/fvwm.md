# fvwm

muon talks to fvwm only through World View: `GotoPage` when a cell is pressed,
the middle button's window commands, and the pager module behind its setting
(foreign-windows.md). Verified in `fvwm-rig`, fvwm3 1.1.5, 1600x900.

## Struts

muon types its window `_NET_WM_WINDOW_TYPE_DOCK` and sets
`_NET_WM_STRUT_PARTIAL` and `_NET_WM_STRUT`. fvwm3 honors them and follows
changes live: a window maximized after each change spanned x 0 to 1439 with
the shelf 160 wide, 0 to 1359 at 240, 200 to 1599 with the shelf on the
left. A window maximized before a change keeps its size until maximized
again. fvwm3 leaves `_NET_WORKAREA` at the full screen. So `config` needs no
`EwmhBaseStruts`.

With a side shelf and a bottom one a maximized window keeps off both, whether
the bottom one's strut spans the width between the sides (2026-12-24) or all of
it (2026-12-25).

## Popped-out windows

`move()` before a window is mapped gives fvwm the frame's corner, but the
frame's size is not known then: a window placed just above a bottom shelf,
reckoned by its inside, hung 24 px over it and under it, fvwm's title being
27 px. `PopOut` moves a new window once, when its frame appears
(2026-12-24).

## Styles in `~/.fvwm/config`

```
Style muon !Title, !Handles, BorderWidth 0, Layer 5, EWMHIgnoreStackingOrderHints
Style MuonWorldView !Title, !Handles, BorderWidth 0, HandleWidth 0, \
    Sticky, WindowListSkip, CirculateSkip, NeverFocus, !Iconifiable
```

- fvwm makes a dock sticky but gives it a title, and `config` sets
  `Style * NoDecorHint`, which ignores Qt's frameless hint.
- fvwm puts docks in layer 6 with the dialogs and picture-in-picture windows
  `config` raises there. Layer 5 keeps the shelf under them, and takes only
  with stacking hints ignored.
- The second line keeps the pager from showing as an ordinary window before
  its slot takes it.
- `Style` matches with case. Popped-out windows are class `Muon`, so
  `Style muon` leaves them alone; with class `muon` they lost their titles.

## Color selector windows

`Style muon` hits any muon window whose class was not replaced, and fvwm3 leaves a
transient undecorated by default unless a style says `DecorateTransient`. Before
the fix, `xprop` in `fvwm-rig` showed the selector as `WM_CLASS` `muon`/`muon`,
`WM_TRANSIENT_FOR` the settings window, and window types Dialog and Normal; it
had no title or border. The selector is now a `Qt::Window`, shown non-modally,
with `WM_CLASS` `<applicationName>-color`/`Muon` set before it maps. On
2026-11-27 `xprop` showed `muon-color`/`Muon`, no `WM_TRANSIENT_FOR`, and Normal
alone; fvwm drew its title and border. The settings window accepted an Edge edit
with the selector open, a second click on its well raised the same selector,
and Cancel, Escape and the titlebar's Close rejected it and restored the color.
`PalettePageTest` covers the flags, one selector per well and rejection;
window-manager decoration is checked only in the rig.

## World View's middle button

FvwmPager's defaults (`MoveWindow` in `modules/FvwmPager/x_pager.c`), the id
as `0x%x`:

- A click, under 3 px either way (FvwmPager's `MoveThreshold`):
  `WindowId <id> FlipFocus NoWarp`.
- A drop on the grid: `WindowId <id> Move w+<dx>p w+<dy>p`, then
  `WindowId <id> Raise`. dx, dy: the desktop points under the pointer at
  release and at press, apart (`worldPoint`).
- Out of World View: `xcb_ungrab_pointer` at `XCB_CURRENT_TIME`, then
  `WindowId <id> Raise` and `WindowId <id> Move Pointer`.

Verified on 2026-11-29 in `fvwm-rig` (3x3 pages, the shelf 160 wide on the
right, cells of 46), the pointer driven by `xdotool`, read with `xwininfo` and
`xprop -root`:

- A click on an `xmessage` set `_NET_ACTIVE_WINDOW` to it; on one on another
  page too, leaving `_NET_DESKTOP_VIEWPORT` and the pointer where they were. A
  press that moved 2 px stayed a click. `xclock` and `xeyes` take no focus.
- A drop two cells right and one down took a client from (205,627) to
  (3405,1527), the same spot on page (2,1), where the dragged rectangle had
  been drawn. A drop put its window on top of the normal windows in
  `_NET_CLIENT_LIST_STACKING`. `w+` needed no fallback to FvwmPager's `v+`.
- `Move` keeps a window in the working area of the page it mostly lands on
  (`GetMoveArguments` in `fvwm/move_resize.c`, unless `ewmhiwa`): dropped
  across the shelf's place, a frame stopped with its right edge at 1440 on the
  current page and at 3040 on page (1,0); dropped past the bottom, at 900.
- Hand-off: with the button held the window put its frame's top left at the
  pointer and followed it; on release it stopped. Left clicks and drags worked
  after. Without the ungrab, `Raise` took but `Move Pointer` did nothing: the
  press's implicit grab kept fvwm from grabbing. Qt's press is XI2, and the
  core `UngrabPointer` ends it too (`ProcUngrabPointer` in xorg-server's
  `dix/events.c` checks only the client). Qt never sees the release; its next
  XI2 event carries the buttons and resets them (`handleXIMouseEvent`).

EWMH equivalents, for World View without fvwm (read in fvwm3 1.1.5's
`fvwm/ewmh_events.c`, not run):

- `GotoPage`: `_NET_DESKTOP_VIEWPORT`, in pixels (`ewmh_DesktopViewPort`).
- The drop: `_NET_MOVERESIZE_WINDOW` (`ewmh_MoveResizeWindow`, line 208),
  which fvwm handles as a configure request, not through `Move`.
- The hand-off: `_NET_WM_MOVERESIZE` with `_NET_WM_MOVERESIZE_MOVE`, which
  runs fvwm's interactive `Move` (`ewmh_MoveResize`), without `Pointer`: the
  window does not jump to the pointer.
- The click: `_NET_ACTIVE_WINDOW`, which runs `EWMHActivateWindowFunc`.

To check:

- Whether `_NET_MOVERESIZE_WINDOW` keeps a window clear of the shelf as `Move`
  does.
- A release before `Move Pointer` arrives: fvwm would start the move with no
  button held and end it on the next press. Not seen with `xdotool` steps 50
  ms apart.
- A sticky window dropped on another page.

## FvwmCommand

- Module configuration sent at runtime behaves as if read from `config`.
- `$[infostore.*]` in a line sent at runtime expands when the line runs, as
  in a file read with `Read`; the note in `~/.fvwm/AGENTS.md` saying
  otherwise is wrong for infostore. muon sends no `$[...]`.
