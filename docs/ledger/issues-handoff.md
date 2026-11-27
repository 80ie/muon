# Handoff: issues #18 to #22

Planned with the owner on 2026-11-27; no code was written. This is step 18 of
`order.md`. Each part below says what the owner decided, where the code is,
what to build, how to check it, and what to write in the wiki. Read
`AGENTS.md` (the same file as `CLAUDE.md`) first; its rules hold throughout.

## Ground rules for this step

- Order: #20, #19, the World View refactor, #18, #21, #22. Each is its own
  commit or commits, green under `cmake --preset dev && cmake --build --preset
  dev && ctest --preset dev`, then a release installed to `~/.local`.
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

## Design-doc lines (for the owner to paste)

`docs/design/plugins/world-view.md`:

```
- Icons: each window's icon, 16 px, centred in its body; only where it fits. On by default.
- With Pager on, Icons sets FvwmPager's MiniIcons.
- Window frames: Always / Never / By size (Photon's; By size, the default, hides windows when a page's cell is under 18 px).
- Middle-drag moves a window to another page.
- Dragged out of World View: the real window follows the pointer (fvwm's move).
- Middle click without moving: focuses the window.
- Dropped windows are raised and kept clear of the shelf.
```

`docs/design/plugins/media.md`, Display Options table:

```
| Alignment     | Combo box | Left             | Title and subtitle       |
```

`docs/design/palette.md` (or `settings/settings.md`):

```
- Color selector: its own window, decorated by the WM, not modal. One per well.
```

`docs/design/items.md`:

```
- Padding: face above and below an item's content. px, default 0. Shelf only, not popped-out windows.
- On every item's page but Separator, in its own section `Layout`.
```

## 1. #20: the colour selector as its own window

The owner's report: under fvwm the selector comes up with no title or border.

**Cause, to verify first.** Two things stack:

1. `ColorWell::mousePressEvent` (`src/settings/colorwell.cpp:45`) makes a
   `ColorSelector` (a `QDialog`, parent the well) and calls `open()`. The
   selector never calls `setWindowClass` (`src/panel/windowclass.cpp`), as the
   settings window does (`src/settings/settingswindow.cpp:235`). So it keeps
   Qt's WM_CLASS `jian`/`jian`, and the owner's `Style jian !Title, !Handles,
   BorderWidth 0, Layer 5, EWMHIgnoreStackingOrderHints`
   (`~/.fvwm/config:813`) applies to it.
2. Qt 6.12 sets `WM_TRANSIENT_FOR` on every window of type `Qt::Dialog`
   (`qxcbwindow.cpp`, `isTransient()` and `updateWmTransientFor()`; with no
   transient parent it points at the client leader). fvwm3's default is
   NakedTransient: a transient gets no decorations unless a style says
   `DecorateTransient` (`fvwm/add_window.c:1831`). A widget of type
   `Qt::Window` gets no `WM_TRANSIENT_FOR`, parent or not.

Check with `xprop` on the open selector in the rig before changing anything:
WM_CLASS, WM_TRANSIENT_FOR, _NET_WM_WINDOW_TYPE.

**Decided.**

- The selector is its own window: type `Qt::Window` (`QDialog`'s constructor
  keeps a window type it is given), WM_CLASS `<applicationName>-color` and
  `Jian` through `setWindowClass(winId(), …)` before it is shown, shown with
  `show()`, not modal. The settings window stays usable while it is open.
- Cancel, Escape and the window manager's close all reject, and a rejected
  selector puts the well's colour back (that connection exists).
- One selector per well: a second click on a well whose selector is open
  raises and activates it (keep a `QPointer` in `ColorWell`).
- Only the selector. The other popups (unsaved changes, the preset prompts,
  Browse… on New Item, sound's icon chooser) stay as they are; the owner
  decided that.

**Check.** In the rig: `xprop` shows the new class, no WM_TRANSIENT_FOR,
`_NET_WM_WINDOW_TYPE_NORMAL`; fvwm draws a title and border; the settings
window takes clicks while the selector is open; Cancel puts the colour back.
There is no unit test for window-manager decoration; say so in the commit
body.

**Wiki.** `fvwm.md`: `Style jian` hits any jian window whose class was not
replaced; fvwm3 leaves transients naked unless `DecorateTransient`; how you
verified both. `palette.md` (its last lines mention Escape closing the
selector): update if that changed.

## 2. #19: Media's alignment

**Decided.** One `Alignment:` combo in Display Options, entries Left, Center,
Right, for both the title and the subtitle. Default Left, which is Photon's CD
Player. Alignment applies only to text that fits; scrolling text is unchanged.

**Code.**

- `MediaSettings` in `src/widgets/media.h`; read in `readMediaSettings`
  (`src/widgets/media.cpp`), store key `alignment`, values `left`, `center`,
  `right`; a missing or bad value means left. Write it beside the others.
- The page: `Media::settingsPage()` in `src/widgets/mediapage.cpp`, a
  `QComboBox` in the `rows`, after Subtitle.
- Painting: `src/widgets/mediapaint.cpp:106` draws at `rect.left() +
  textInset`. Compute x from the alignment for text that fits; for Right
  mirror the left inset against the fill's right edge (`fillRight` is the etch
  and outline on the right), so the last glyph's ink stands as far from the
  right as the first does from the left.

**Test.** A pure function for the text's x (in `medialayout.h`, tested in
`tests/medialayout_test.cpp`): left, center and right for a field and a text
width.

**Wiki.** The CD Player entry in `drawing.md`; the media keys in `config.md`.

## 3. World View's windows carry their id

A commit of its own that changes nothing on screen, so #18 and #21 are small.
`WorldWindow` (`src/x11/pages.h:20`) gains `quint32 window`, filled by
`worldWindows()` from `Client::window`. Update `tests/pages_test.cpp`.

## 4. #18: icons and window frames in World View

**Decided.**

- `Icons`, a checkbox, on by default (a jian addition stays on; turning it off
  gives back Photon's look).
- The icon is 16 px, centred in the window's body (inside the rim, under the
  1 px title row), and drawn only where the body holds all of it. Otherwise
  nothing. (FvwmPager 1.1.5 crops instead, `x_update.c:378`; the owner chose
  to skip.)
- With the Pager setting on, Icons decides FvwmPager's `MiniIcons`, which
  `pagerLaunch` now always sends (`src/widgets/worldview.cpp:124`).
- Photon's frames option joins this step: `Window frames:` with `Always`,
  `Never`, `By size`, default By size. Photon's own labels are `Display
  windows frames:` and `Depending the size of the worldview` [sic]; the
  shorter ones keep to AGENTS.md's words-on-screen rule. What it does, from the
  decompile (`docs/research/ghidra/out/worldview.c`, the function with the
  `== 2` test near line 384): Never draws no window rectangles; By size draws
  none while the cell's shorter side is under 18 px; Always draws them. jian's
  cells are square, so By size hides windows when `WorldLayout::cell < 18`.
  The owner's shelf has 54 px cells, so By size changes nothing for them.
- The frames radios apply to jian's drawing only: hide them with Pager on, as
  Desks and Desk height hide with it off. Icons shows in both.

**Code.**

- `WorldViewSettings` (`src/widgets/worldview.h:19`): `bool icons = true` and
  the frame mode. Store keys `icons` (flag) and `frames` (`always`, `never`,
  `size`). `readWorldViewSettings` and `writeSettings` in `worldview.cpp`.
- The page, `WorldView::settingsPage()` (`worldview.cpp:197`): Photon's page
  is a plain body with the radio group (`docs/design/imgs/worldview-settings.png`;
  look at it before and after, see `docs/design/qnx-reference.md`).
- The icon: choose it the way tasks do (`drawIcon` in
  `src/widgets/tasks.cpp:96`: `prefersThemeIcon`, `appIcon`, `iconFor`, at the
  device pixel ratio). The icons are already in each `Client`
  (`WindowModel::clients()`), so no X request is needed; carry them into
  `WorldWindow` or look them up by window id when the world changes. Do not
  look up a theme icon in every paint.
- Drawing: `paintWindow` in `src/widgets/worldpaint.cpp:24`. The body is the
  rect under the title row. Unfocused windows draw the icon as it is.
- Frames: skip the windows loop in `paintWorld` for Never, or for By size
  when `layout.cell < 18`.

**Tests.** Pure functions: where the icon goes in a window's rect (none when
it does not fit), whether a layout shows windows for each mode, and that
`pagerLaunch` sends `MiniIcons` only with icons on (`tests/worldview_test.cpp`).

**Wiki.** The World View entry in `drawing.md`; the worldview keys in
`config.md` (line 146 lists them).

## 5. #21: middle-drag windows in World View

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

## 6. #22: per-item padding

The owner's words: the shelf's Spacing is worth keeping, but more useful to
them is a bit more face above and below an item's content (their screenshot:
Media's title field sits right under the item's top edge). Per item, because
World View looks best as it is.

**Decided.**

- One number, `Padding:`, in px, the same above and below. Default 0, which
  is today's look. Range 0 to 20 (`tallestSpacing`).
- Face rows inside the item's raised box, above and below the widget. On a
  side shelf that is above and below; horizontal shelves are later.
- On every item but Separator, which takes the spare room anyway.
- The settings window adds it, not the plug-in: a section of its own,
  `Layout`, under the plug-in's groups, with the `Padding:` row. Style the
  spinbox like the shelf page's `Spacing:` (`src/settings/layoutpage.cpp:40`:
  right-aligned, `spinWidth`, no keyboard tracking).
- Shelf only: a popped-out window ignores it.

**Code, two commits.**

1. No visible change: the shelf learns a padding per slot at 0. Find where a
   slot's box and its widget's geometry are worked out (`src/panel/panel.cpp`,
   `render.cpp`, `layout.cpp`); the slot's natural and minimum heights grow by
   twice the padding, the widget sits that far in, and the box's face fills
   the rows. Extend `tests/layout_test.cpp` or `tests/panel_test.cpp`.
2. The setting: `padding` in `[items.<key>]` beside `name` and `window` (the
   program's, not inside `settings`), written only when not 0. `ItemConfig`
   in `src/panel/config.h:17` and its read and write in `config.cpp`; a round
   trip in `tests/config_test.cpp`. The section on the item's page
   (`src/settings/itempage.cpp`). Cancel and Apply cover it as they cover the
   name.

**Wiki.** `drawing.md`'s Inset rule ("An item keeps no room of its own above
or below its content") and `config.md`'s `[items.<key>]` list.

## Also noted this session

- Generate replaces From Image in the spec (`docs/design/palette.md`,
  `settings/settings.md`); the code still says From Image
  (`src/settings/settingswindow.cpp:147`). Step 17.5 in `order.md`.
- The owner has collected settings icons in `icons/settings/big/` (header
  icons) and `icons/settings/tree/` (tree icons), named by what they are for.
  Their descriptions are still being written, so wait for the owner before
  wiring them in (step 17.6). `/icons` is git-ignored: an icon jian uses is
  added with `git add -f` and listed in `qt_add_resources` in
  `CMakeLists.txt` (around line 128).
