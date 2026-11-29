# Handoff: issue #21

Planned with the owner on 2026-11-27. #18, #19, #20 and #22 are done and
closed; their facts are in the wiki. This is step 18.5 of `order.md`.

## Ground rules for this step

- Each change is its own commit or commits, green under `cmake --preset dev &&
  cmake --build --preset dev && ctest --preset dev`, then a release installed
  to `~/.local`.
- Close each issue once its commit lands: `gh issue close <n> -c "<sha>"`.
- Do not edit `docs/design/`. The owner pastes the lines in "Design-doc lines"
  below. If one is missing when you get there, the decisions in this file are
  the spec; do not ask again about anything decided here.
- Anything that talks to fvwm or depends on window-manager behavior is checked
  in the fvwm rig (`docs/wiki/testing.md`). Record each fact you verify in the
  wiki with how you verified it, in the same commit.
- Never modify `~/.fvwm`. Reading it is fine.
- Research material is in `docs/research/` (not in git); Photon's `/usr` is
  `docs/research/qnx-vm/usr`. fvwm3 1.1.5 and Qt 6.12.1 sources are in
  `/var/cache/distfiles` (`fvwm3-1.1.5.tar.gz`,
  `qtbase-everywhere-src-6.12.1.tar.xz`); unpack them into the scratchpad.

## Design-doc lines still to paste

`docs/design/items.md`:

```
- Padding: face above and below an item's content. px, default 0. Shelf only, not popped-out windows.
- On every item's page but Separator, in its own section `Layout`.
```

## #21: middle-drag windows in World View

The issue: "to better match FvwmPager functionality". Photon's World View
dragged windows too (`PhInitDrag` in `worldview.so`).

**Decided**, all as FvwmPager does by default (man FvwmPager, "Mouse <N>
MoveWindow"; `modules/FvwmPager/x_pager.c` around lines 1790 and 1880):

- The middle button on a window starts it. Under 3 px of movement it is a
  click: the window is focused, `FlipFocus NoWarp`.
- Past 3 px the window's rectangle follows the pointer, keeping the offset at
  which it was grabbed, drawn on top; the window itself does not move yet.
- Released over the grid: the window moves there, then is raised. fvwm's
  `Move` keeps it inside the working area, so it stays clear of the shelf.
- Dragged out of World View: hand the window to fvwm, which moves it on screen
  under the pointer until the button is released.
- Through fvwm commands, the way `GotoPage` goes (`WorldView::send`, one
  `FvwmCommand` batch at a time). World View runs only under fvwm, so no option
  and no fallback.
- Left click still goes to a page. With the Pager on, FvwmPager does all this
  itself. Sticky windows can be dragged like the rest; fvwm decides.

**Commands**, with the id as `0x%x`:

- Click: `WindowId <id> FlipFocus NoWarp`.
- Drop: `WindowId <id> Move w+<dx>p w+<dy>p`, then `WindowId <id> Raise`.
  A relative move (`w`) carries the frame with it, so the client-vs-frame
  offset does not matter; dx, dy are the drag in desktop pixels. FvwmPager
  sends an absolute `Move v+Xp v+Yp` instead; use that if `w+` misbehaves.
- Hand-off: release the implicit X pointer grab the button press gave jian
  (`xcb_ungrab_pointer` with `XCB_CURRENT_TIME`, as FvwmPager's
  `XUngrabPointer` before it hands off), then `WindowId <id> Raise` and
  `WindowId <id> Move Pointer`. Without the ungrab fvwm's own grab may fail.

**Code.** `WorldView::mousePressEvent` (`worldview.cpp:303`) gains move and
release handlers. Pure functions in `worldlayout.h`, tested in
`tests/worldlayout_test.cpp`: the topmost drawn window at a point (windows are
bottom to top; hit-test the rect `worldArea` gives, clipped to the grid), and
a pixel delta in the grid as desktop pixels (the inverse of `worldArea`'s
scale, page / (cell − 2)). With frames hidden no window is hit, so the middle
button does nothing.

**Check in the rig.** A drop lands on the page and spot expected; a drop over
the shelf is pushed clear of it; the hand-off moves the window with the
middle button held and ends on release; a click focuses.

**Wiki.** `fvwm.md`: the commands and what was verified. Also the EWMH
equivalents, for the day World View leaves fvwm: `_NET_DESKTOP_VIEWPORT` for
GotoPage, `_NET_MOVERESIZE_WINDOW` for the drop (fvwm3 handles it,
`fvwm/ewmh_events.c:208`), `_NET_WM_MOVERESIZE` with MOVE for the hand-off
(fvwm3 runs its interactive `Move`).

## Also noted

- The owner has collected settings icons in `icons/settings/big/` (header
  icons) and `icons/settings/tree/` (tree icons), named by what they are for.
  Their descriptions are still being written, so wait for the owner before
  wiring them in (step 17.6). `/icons` is git-ignored: an icon jian uses is
  added with `git add -f` and listed in `qt_add_resources` in
  `CMakeLists.txt` (around line 128).
