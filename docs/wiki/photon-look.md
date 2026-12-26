# Photon's look

Photon 6.2.1's shelf, pixel by pixel: the target of muon's default theme.
Measured on `docs/design/imgs/` (1024×768, 16-bit) and checked against the
decompiled `libph.so.2` and plug-ins in `docs/research/qnx-vm/usr`. Two models built from
the code reproduce every edge pixel they were run against: the button edge
(1454 pixels) and five task buttons in three screenshots. Colors are the
true 24-bit values; the screenshots show them rounded to 5-6-5, so `d8d8d8`
appears as `dedbde` and `a6a6a6` as `a5a6a5`. Sizes are pixels at 1024×768.
Researched 2026-11-24.

## Color

- **Defaults** (`basic_dflts`; the HTML docs are wrong here): face `d8d8d8`
  (`d9d9d9` in the taskbar; the screenshots cannot tell them apart), text
  black, outline `4b4b4b`, text fields `f4f4f4`, balloons `feffb1`, active
  titlebar `5c8bdf`, desktop `bdbdaa`.
- **Light and dark** are a base ±n on each sRGB channel, clamped
  (`PgCalcColorContrast`). Each part derives from its own base, not from
  one face: face `d8`, sunk `c0`, cells `c4` and `c8`. The amounts:
  - ±50: every shelf item's box, the shelf's ridge, task buttons, headers;
  - ±20: button gradients and flat bevels;
  - ±40: button bevels, World View's window rectangles;
  - ±60: window frames.

  On light and mid greys ±20 is about ±0.062 OKLab L, ±50 about ±0.15.
- **Translucent lines.** Etches are black at 20/256 on top and left, white
  at 40/256 on bottom and right. The slider's groove and the thumb's shadow
  are translucent too.
- **Gradients** (`PgDrawGradient`, drawn by `libphrender`): both ends are
  first scaled by 255/256 and rounded down (`ec` becomes `eb`); the table has
  as many colors as rows, a step being the difference over the *row count*
  rather than one less, in 16.16 fixed point rounded down; the last row is
  the scaled end itself. So 11 rows from `ec` to `c4` run `eb e7 e3 e0 dc d8
  d5 d1 cd ca c3` and 13 rows from `f0` to `c8` run `ef eb e8 e5 e2 df dc d9
  d6 d3 d0 cd c7`. Both reproduce every row of the CD Player's buttons and
  the Volume thumb on the screenshot after 5-6-5 rounding. (Searching both
  ends over the rows, 235/195 is the one pair that fits the buttons, and
  239/199 fits the thumb: each the end less 1, as the 255/256 gives.) A
  linear ramp from end to end does not fit: it leads by a row at the top and
  has no drop at the end.

## Edges

Outside in: etch, outline, bevel.

- **Etch.** Its top-right and bottom-left corner pixels are left alone.
- **Outline.** A full 1 px rectangle in `4b4b4b`.
- **Bevel.** 1 px, light top and left, dark bottom and right; its top-right
  and bottom-left corner pixels are dark. Pressed swaps them.
- **PtSeparator, etched in.** 2 px, base−20 then base+20, dark above or left.

## The shelf

- **Ridge.** On the inner side, 6 px, the same on every edge: outline `4b`,
  face+50 (`ff`), face, face, face−50 (`a6`), outline `4b`, left to right
  (top to bottom on a horizontal shelf), on a left shelf and a right one
  alike. The light never changes side. The bevel is a box between the outlines, so each end has a
  cap in it, light at the top or left and dark at the bottom or right (`taskbar.png` row 0 and x 0,
  `leftsidebar.png` x 1023).
- **No inset, no rule.** Content runs from the screen edge to the ridge:
  129 px in a 135 px shelf. Items abut. Each draws its own raised 1 px box,
  its base ±50, so between two items the upper one's dark row sits on the
  lower one's light row. The screen edge is the item's own edge.
- **Closed** leaves the ridge alone, 6 px. A side shelf then stands above the
  whole of a closed bottom one, its ridge ending in its cap with no mitre
  (`leftsidebar.png` rows 761 and 762).
- **Corners.** The bottom shelf runs the full width and the right-hand one
  ends on it: from row 743 of `taskbar.png` the bottom shelf's face runs to x
  1023, and in `double-taskbar2.png` its clock stands there. The two ridges
  mitre round the desktop, the side's columns 889 to 894 turning into rows 737
  to 742, and the side's items run to row 742, over the ridge's end. In the
  square where they turn, the bevel of the bottom ridge's second row is missing
  (face at x 889 and 890 of row 738), and the last two rows run on.
  `paint::mitre` draws it; the other three corners are not in the screenshots
  and are the same turned over, lit from the upper left. Each shelf is a window
  of its own: the side one covers the end of the bottom one's ridge
  (`shelfRoom`), which that one's mask cuts out, as the window manager decides
  which is above. With `corners` the sides' (config.md) the two change places,
  and the pixels where the ridges turn stay the same. Checked under fvwm3 in the
  rig both ways, with a shelf on every edge, and with one of them closed.
- **Drag.** On release the thickness w becomes 26·⌊(w+8)/26⌋+5, on every edge
  alike: 31, 57, 83, 109, 135 (`FUN_080503fc`). Under 7 it closes. Only a
  drag snaps. muon steps by the same 26 px, the tray's slot: 26n+6 on the top
  and bottom (32 to 136), and 26n+20 on the sides (98 to 410), so that n tray
  icons fit inside the ridge, the tray's box and its insets
  (`standardThickness`). Nearer the edge than halfway to its least thickness it
  closes (`draggedThickness`), with or without the steps, and its ridge drags it
  open again.
- **Lengths on a horizontal shelf**, from each plug-in's sizes: the clock its
  text and 6 (box 24 tall), Volume its widgets or 100, whichever is more, the
  taskbar what its columns take. A group's header lies at its left end, its
  own width long and as tall as the shelf (`FUN_08050d14`).
- **The clock in a row**, measured on `Screenshot_qnxnc621_2026-11-24_13:59:11.png` (31 px) and
  `double-taskbar2.png` (57 px): inside its box 5 px of face before the text's advance and 5 after,
  so a `T` starts 5 px in and ink ending in `M` leaves 6. Capitals on rows 751 to 758 and 738 to
  745, centred. Glyphs as muon's; Photon's space is 1 px wider.

## Items

- **Group header.** 129×19. A raised box (`ff` top and left, about face−48
  bottom and right). A toggle cell 15×17 at x 1, fill face−20 (`c4`), darker
  than the label; − is 6×2 at (4,7) in the cell, + is 6×6 with 2 px arms,
  both `606060`. The name in bold from x 19, black.
  - **muon** (`paint::titlebar`, drawn by `Lineup` directly above the item's box, no gap): the
    raised box is `paint::box`, whose ±50 gives `ff` and `a6` on `d8`. Compared with the open
    header of `leftsidebar.png` (rows 259 to 277), muon's render at scale 1 matches in height
    (19 rows), the cell (15×17 at (1,1)), the − at (4,7) in it, the name's first column (19)
    and its capitals' top row (4 rows below the box's). The + is not in any screenshot: 6×6
    centred on the − (at (4,5) in the cell), 2 px arms. Font: the workspace's, bold
    (`QFont::setBold`), cut with `paint::elided` 2 px short of the right edge.
    At the left end of a row it is `paint::titlebarLength` long, which ends
    2 px after the name, and as tall as the shelf: box and cell fill it, the
    glyph and name are centred.
- **Separator.** Fills its slot, with no raised box. Its top and bottom
  rows are the `4b` outline; inside them a row under the top and a column
  on the left are `c0`−50 (`8e`), and the rest is `c0`. No light edge and
  no line on the right. The item above ends in its dark row (`a6`) on the
  top outline, the one below starts with its light row (`ff`). The taskbar's
  own empty room looks the same. Measured in
  `Screenshot_qnxnc621_2026-11-24_13:59:11.png`, rows 237 to 427 of a
  right-hand shelf, and in `leftsidebar.png`, row 200 of a left-hand one
  (x 0 `8c`, x 128 `c6`).
  - **Photon** puts the dark column on the left on either side of the screen:
    on a left-hand shelf it is at the screen edge, away from the ridge.
  - **muon differs, on purpose.** The column is on the inner side, next to
    the ridge: the left one on a right-hand shelf (as Photon's), the right
    one on a left-hand shelf (unlike Photon's). It follows the shelf when
    the side changes.
  - **On a horizontal shelf** the outline is on its first and last columns,
    rows 716 to 767 of `double-taskbar2.png` (x 464 and 749), the dark row
    on top (717) and the dark column on the left (465), with no line at the
    screen's edge: a right-hand shelf's, transposed.
- **Task button.** 125×22, 1 px apart, on a raised plate of face that fills
  the item. Two rings: outer sunk, inner raised, both ±50; fill flat `d9`.
  - Focused: the inner ring becomes a black outline plus face−50 on top and
    left only; fill `f9f4e4`; the icon moves 1 px right; text stays regular.
  - Minimized: as unfocused, plus a 4×4 ◢ in `404040`, its corner pixel 4 px
    from the button's last row and column (measured on `task_thumbnailed.png`).
    No other sign; the order stays the opening order.
  - The program's own icon at native size (up to 24×18) at (5,1); text 4 px
    after it, cut with three ASCII dots.
  - No hover look. A balloon shows the title only when it is cut.
  - Right-click is the window manager's own window menu.
  - On a horizontal shelf: rows = ⌊(thickness−6)/22⌋, filled down each
    column first; width = min(125, ⌊(w−3)/cols⌋−1), no minimum, no scroll.
    Verified in `taskbar.so` (0x1eec) and in pixels: `taskbar.png`, a 31 px
    shelf, has its plate at x 83 to 589 and buttons of 125 from x 85, 126
    apart, on rows 745 to 766; `double-taskbar2.png`, 57 px, has buttons on
    rows 719 to 740 and 742 to 763, 3 rows of face left under them, and
    its five windows down each column first. The item is only as long as
    its columns, 126 each and 3, and the separator takes the rest.
- **Clock.** 129×23, one line centred: `Tue-24 09:17PM`, which is Qt's
  `ddd-dd hh:mmAP`, in the C locale. Short of room it drops the date, then
  the seconds, then AM/PM, then shows nothing.
- **World View.** 129×129 on a `c0` base. Inside, a sunk box (outline
  `4b`, 2 px from the pane's bevel on top and left, 3 px bottom and right),
  etched in the face's −20 (`c4`) on top and left and +20 (`ec`) below and
  right, the corners light, holds a white lattice and 3×3 cells of 38×38.
  Other cells about `c4c5b0`; the current one about `e4e0da`, outlined `4b`.
  Windows are scaled into the cell:
  - focused: `4b` outline, a `8c8cff` rim, a title row at −40, a body
    at +40;
  - unfocused, as shown (5-6-5): border `848a7b`, rim `b5b6c6`, title row
    `adaebd`, body `bdc3c6`. Each is the focused color a quarter mixed into
    the cell color, the border `4b` half mixed in; fitted by hand, and
    exact with a cell red of `c0` to `c2` rather than `c4`.

  FvwmPager can draw the grid, lattice, cell colors and a current-desk
  outline (a cell-sized colorset pixmap), but not the rims or title rows.
- **CD Player.** An item 129×44 in its box, so 127×42 inside it.
  - A display field 123×21, 2 px in from the box's sides and 1 px under its
    top: etch, outline, a bevel of `f4`−50 on top and left only, fill
    `f7f7f7`, PrimaSans Mono 11 px. The text is black, its first glyph's ink
    3 px in from the etch, capitals on the rows 6 to 13 of the field. The
    title rotates one character every 500 ms, always, through
    `title ...   title ...   title ...  ` (the last with two spaces); the
    screenshot is at rotation 32, so it shows `CD Player ...  CD`.
  - Below, 1 px under the field and 2 px above the box's bottom, four
    buttons 23×17 with no gap, centred (18 px in on the left, 17 on the
    right): etch, outline, a bevel of face ±40, an interior 17×11 running
    from `ec` to `c4` down, holding bitmap glyphs (rewind and fast-forward
    8×7, stop 6×6, play 4×7, pause 5×7), centred and floored in it.
- **Volume.** An item 129×24 in its box, so 127×22 inside it, the content 3 px
  in from each side and 2 above and below. Coordinates are the item's, the
  box included. Drawn in this order: groove, ticks, handle.
  - Speaker 14×16 at (4,3): the two images of `volume.so` (waves; none when
    muted), true colors, no bevel and no fade.
  - Slider x 22 to 124, y 3 to 20. The handle is 11×18, the thumb its
    upper left 10×17; the thumb's left runs 22 to 114, travel 92.
  - Thumb on the base `dc` (`d9` is the class default; the shelf's PhAB sets
    it, 22020), both contrasts 20: outline `4b`; a 1 px bevel of `dc`±20 (`f0`, `c8`), light on top
    and left, dark on bottom and right, the top-right and bottom-left pixels
    light; the 6×13 face a gradient from `dc`+20 to `dc`−20 (rows below);
    a shadow of black at 64/256 on the handle's right column (rows 4 to 19)
    and bottom row (columns 23 to 32), the thumb's own pixels left alone.
  - Groove, x 27 to 119 (the slider less 5 each side, half the handle's
    thickness 11, which PhAB 22007 gives as 10 and Photon makes odd), rows 9
    to 13: `c0`, `80`, `40` each at 50% over what is there, the outline, white
    at 50%; a 2 px cap of `80` at 50% in rows 11 and 12 at x 26 and 120.
  - Ticks, 2×2 at rows 18 and 19, on five divisions of the groove's 93
    pixels: columns 27 + ⌊93k/5⌋ for k 0 to 5, the last held to 92 (27, 45,
    64, 82, 101, 119). Pixels: white 50% top left, grey `88` 50% top right
    and bottom left, black 50% bottom right. The first is under the thumb at
    volume 0.
  - Blends are made on the 16-bit screen's 5-6-5 components, not on 24-bit
    colors: the shadow over the groove's `cc` shows a red of 18 in 5 bits
    (25 × 192 >> 8) where a 24-bit blend gives 19, so the red and green of
    those pixels (column 32, rows 9 to 13) have no grey. Five pixels of the
    pane differ from muon's render for that reason, and no more.
  - Read from the decompiled `slider_trough_draw`, `slider_slider_draw`,
    `PtSliderNextMajorTick` and `rl_gradient_CreateGradient`, and checked
    against the pane in `plugin_cdplayer-sound.png` at volume 0.
- **CPU Load Monitor.** Meters are sunk troughs 16 px tall (outline, dark top
  and left, fill `bdbdbd`) holding a raised, tinted block.

## Settings window

Measured on `settings-overview.png`, `settings-launcher.png` and `clock-settings.png`. They
are 5-6-5, so each shown value stands for a range of true colors (`9c9a84` is red 152 to 159,
green 152 to 155, blue 128 to 135). `widgetPalette` (`src/palette/widgetpalette.cpp`) writes
each as a base ± n, and `tests/widgetpalette_test.cpp` checks that the default palette shows as
the screenshots do.

- **Window, buttons, labels:** the face (`dedbde` shown). **Text fields** and the tree pane: the
  field color (`f7f7f7` shown).
- **Tree rows:** every 22 px, 19 px of `efefef` and 3 px of the pane between: 1 above a band,
  2 below. `ef` is face+20 (`ec`), the button amount, so `Midlight`. `ShelfTree` draws them.
- **Tree nodes.** Each level is 13 px, the first column holding a top node's triangle and the cell
  after it its icon and text. The 18×17 icon is 2 px into the cell and 1 under the band's top;
  matched against 12 rows of `settings-overview.png` it differs in no pixel, and at scale 2 Qt
  draws it as exact 2×2 blocks. The text starts 2 px after the icon, its baseline 14 px under
  the row's top. A node with nothing under it has no triangle. Open, the triangle points down: 9
  wide, 5 tall, centered on the level's column and the band. Closed, it points right: 5 wide, 9
  tall, from 1 px left of the center, each row's last pixel on the slant at 40% (`a5a2a5` shown on
  `ef`, which a blend of ink+50 and `ec` at 0.4 fits). Its color shows `313031`: ink+50 (`32`).
- **Guide lines.** 1 px, `e7e3e7` shown, so field−20 (`e0`). One at the center of each open node's
  column, from the row under the triangle's tip to the bottom of the node's last descendant,
  over the selection bar. None at a closed node, and none joining a node to its next sibling.
- **Selected row:** a bar `9c9a84` with white text, and in `settings-overview.png` a `949aff`
  rim round the bar, which `settings-launcher.png` and `worldview-settings.png` do not show:
  it marks the focus. muon draws it in the palette's `window` (`8c8cff`), which shows 8 and 14
  off in red and green, and not otherwise. desk−44 (`989984`) shows exactly; desk−40, the bevel
  amount, shows `9c9e8c`, 4 and 8 off in green and blue, and the desktop `bdbdaa` fits at −35 to
  −37. Kept desk−44. The text is the ramp's lightest tone.
- **Disabled text** (Before, After, Remove, Font…): `7b7d7b` with a white copy 1 px down and right.
  outline+50 (`7d`) shows exactly; `Disabled` text roles take it. Fusion draws no white copy.
- **Button edges:** outline `4a494a` shown (`4b`), bevel light `ff` (face+40), dark `b5b2b5`
  (face−40, `b0`), and `c6c7c6` (face−20) between. `Light`, `Dark`, `Mid` and `Shadow` take
  these, but Fusion draws its own edge from the window color, darker(140) (`9a`), so its
  buttons' edges are lighter than Photon's. Left to the chunk that draws the buttons.
- **Frame.** `settings-overview.png` is 652×432 with the window manager's frame: 5 px each side,
  16 above (14 of titlebar), 4 below. The client is 642×412 at (5,16). Its outline `4b` is 1 px on
  the left, right and top, across above the well and down the divider at x 227 (client pixels);
  none under the well. The left pane is 226 wide, the right 413, both 378 tall.
- **Panes.** A flat bevel of face+20 on top and left and face−20 on bottom and right, the
  top-right and bottom-left pixels dark.
- **Title strip.** In each pane under the bevel's top row: 17 rows of Photon's gradient from
  face−20 to face+20 inside the bevel, then a line of black at 64/256 and one of white at 128/256
  across the pane with its bevel columns. Shown over the face they are `a5a2a5` and `efefef`.
  The dark line also crosses the outline and the divider (`4a` shown `31`), which muon leaves.
  Over the bevel's face+20 it shows `ad` where a 24-bit blend gives `b5`: the screen blends 5-6-5
  components and rounds down, as in the Volume's shadow. `bevel_test` has the 17 rows.
- **Text is 12 px**, `TextFont09`, a point over the shelf's: `Desktop` is 49 px wide with the same
  bitmap, pixel for pixel, as PrimaSans BT at 12 px, and `Launch Menu` is 82, `Add Plug-In:` 72.
  The title's ink starts 5 px from the pane's left edge; the capitals end in the 12th row of the
  gradient. muon's settings are in the desktop's font instead, as the owner asked (2026-12-25).
  The sizes here hold a line of Photon's, and `lineHeight` (`src/sdk/section.h`) grows them by what
  a line of the desktop's is taller; a button or a spin box widens for its text. In the 12 px font
  that left every page as it was, to the pixel.
- **Tree box.** The tree inside an etch and a 1 px outline (the text field's), the etch 5 px under
  the strip, 4 px from the left bevel and 5 from the right: 215×316 with the etch. Inside it, the
  tree on `f7`, its scrollbar in the right 15 px.
- **Add row.** A row of button cells 25 tall, 5 px under the box and 6 above the bevel. The
  label's ink starts 7 px right of the box's etch. Before and After are 53×23 outline to outline,
  55×25 with the etch, 7 px between cells, the last 2 px short of the box's right edge.
- **Well.** Under the outline across the window, 32 rows: the sunk base `c0` (shown `c6`), its
  top row and left column sunk−20 (`ad`), no bevel on the right or at the bottom. Cancel and
  Done are 72×25 outline to outline, 74×27 with the etch, 2 px between cells and from the right
  edge, 3 rows under the well's top (its bevel row and 2) and 2 above its bottom. Their `C` and
  `D` are underlined (accelerators); muon's are not.
- **Buttons.** muon's buttons fill those cells, with Fusion's edge, until the chunk that draws
  them. The window opens at its pages' size hints, not Photon's 642×412: the Palette page asks 502
  columns and Media 579 rows (read with a `qWarning` of each page's `sizeHint`, 2026-11-26).
- **Checked** by shooting the window on a private X server at scale 1, rounding it to 5-6-5 and
  comparing with the screenshot: the strips, the box's top and bottom edges, the left half of the Add row with its
  label, and the right edge and divider differ in no pixel but the ones named above.
- **Sections** (`clock-settings.png`, `settings-taskbar.png`, `settings-shelf.png`). Under the
  header, across the pane inside its bevel: an etched divider (face−20 then face+20, `c6` and `ef`
  shown, 2 rows), then the pane's own title strip: 17 rows of gradient, the black 64/256 line and
  the white 128/256 line, 21 rows in all (y 117 to 137 in the clock). The text is the 12 px font,
  its ink 4 px from the section's edge and its capitals ending on the 12th gradient row. Sections
  stand side by side, each strip running to its edge, with an etched rule between: 2 columns,
  face−20 then face+20 (x 151 and 152), from the section's top row (where both are dark, as the
  divider is) to the divider above Remove and Apply (y 342, `c6` over `ef`). The strip's lower
  dark line darkens the rule's two pixels (`94` and `ad` shown), which muon leaves. The left
  section takes its natural width: 143 px of 411 in the clock, 136 of 410 in the taskbar, about
  147 of 408 in the shelf, the rest to the right one. The body starts on the row under the strip
  (y 138) and ends 12 rows above the divider.
- **Plain body** (`worldview-settings.png`, `settings-launcher.png`), a page with no sections.
  Under the header's divider (rows 131 to 133 in the World View, 132 to 134 in the Launcher), the
  first label's capitals start 5 to 6 rows below it and its ink 10 px from the pane's inner edge
  (x 233); a text field's edge is 7 px in. Radio buttons are 14 px rings 20 to 22 px in and 21 px
  apart; a label above a field puts the field's top 18 rows under the label's capitals. muon's
  `Body` has its rows 10 px in and 2 px down, labels left-aligned beside the controls. Measured on
  the pixels of both screenshots.
- **New Item page.** No screenshot of it is in `imgs/`; the owner described it: `New Type:` at the
  left, a list of the types beside it, `Browse...` under the label. muon's is a plain body: the
  label's column is 74 px wide, a Browse button's cell (`settings-launcher.png`: outline x 567 to
  638, etch 566 to 639), and the list ends 4 px short of the pane's inner edge, as that button does
  (etch 639, bevel 644). The list is a `ShelfTree` without the triangles' column in an etch and an
  outline: rows, icons and bar as the tree's, the label's baseline on the first row's. It fills the
  room to 12 px above the bottom, as a section's body does. `Browse…` is a button of that cell
  (74×27: in `settings-launcher.png` the outline is 72×25, x 567 to 638 and y 160 to 184, with the
  etch round it), 3 px under the label, as far apart as two rows. To check: the list's own size
  and rows against the owner's screenshot, which no file holds, and how far under the label
  Photon puts the button.
- To check: Sound's rows for each output (a label, an icon, a name field and Reset) on a machine
  with sound sinks; the test X server has none.
- **Display Options.** Check boxes 14×14 at x 25 (17 from the section) and y 155 (17 into the
  body), 27 px apart, their text 6 px after the box.
- **Font Style & Size.** Labels right-aligned, their ink ending 10 px before the controls, which
  start 66 px from the section's edge and run to 13 px short of its right edge (x 219 to 405 in the
  clock). The first control is 15 rows into the body. Font, Style and Quality are 27 px tall
  with their etch, 3 px apart; Size is 60 wide, the number right-aligned and the arrows stacked in
  a 19 px button column at its right; a text field's edge and fill. The sample box follows 3 px
  under Size: 238×57 with its etch (x 168 to 405, y 273 to 329), a text field's edge and fill, text
  centred and wrapped, its capitals 7 rows under the box's top. Its text is Photon's own sentence;
  muon's is the item's.
- Checked by shooting the Clock's page on a private X server at scale 1 and measuring the same rows
  and columns: the strips, the rule, the sample box and the control rows land on the screenshot's
  offsets. The check boxes lie 2 px left and the combos' drawing is Fusion's, until the chunk that
  draws them.
- **Item header** (`clock-settings.png`, `separator-settings.png`, `worldview-settings.png`,
  `settings-launcher.png`, `settings-shelf.png`). Rows and columns from the page's top left, which
  is inside the pane's bevel and under its strip (image x 8, y 21 in the clock, 233 and 35 in
  World View). The header is 96 rows, `ItemHeader`.
  - The name field is a text field's etch, outline and fill, 159×27 at (53,4). Its text starts
    at x 58 with the cap's last row at 20, two rows over where Qt centres it in the fill.
  - `Name:` has its ink from x 12, the capitals' last row 18. `Type:` starts at x 220 with its last
    row 17, a row over the others. The type's name is a label after it, in the place `Type: `'s
    advance gives, its last row 18. Photon does not kern: its `Ty` has a column between, where Qt
    puts the `y` under the `T`.
  - The white divider is one row, face+20, across the page at y 36. Nothing darker above it.
  - The icon's top left is at (8,45) whatever its size: 34×48 (`new_plugin`, `new_sep`) and 41×46
    (`new_shelf`) matched with 0 differing pixels (a tolerance of 9 on each channel).
  - The description starts at x 62, its first line's capitals ending in row 60 (ascenders from 51),
    a line every 16 rows. A line breaks where Photon's does, as clock and shelf show, wrapped 8 px
    short of the right edge.
  - Under a page with no section strips (separator, World View, launcher) a black divider, 3 rows
    from y 96: face−20, the outline, face+20, across the page. The page below starts at y 99; the
    launcher's field cell is 7 px from the left and its Browse… cell ends 4 px short of the right
    edge; the first ascender is 5 rows (World View) or 7 (launcher) under the divider. muon gives
    such a page margins of 7, 5, 4 and 0. With strips the first section's divider is at y 96 and
    its strip under it, so the header has no divider of its own.
  - The foot of the page, measured in the clock's 357 rows: a divider (face−20 then face+20,
    2 rows) at y 321, 35 rows above the page's last, `Remove` 60×25 with its etch at y 328 (5 rows
    under the divider's last), 4 rows above the bottom. `Apply`, 59 wide, is 2 px right of it and
    ends 2 px short of the right edge; muon has no `Apply` there, and `Remove` takes its place.
    muon's `PageFooter` draws it, with buttons 2 px apart as `Apply` is from `Remove`. A label
    wider than the button less 4 px each side widens it: in the window's font `Remove` is 51 px
    (`QFontMetrics`, 2026-11-26) and `Save As…` 63, which clipped in 60, so it gets 71.
  - Checked by drawing the header at 411 px on an offscreen widget with the default palette, in
    the window's font, rounding to 5-6-5 and comparing: 5 pixels differ from rows 0 to 95 of
    `clock-settings.png` (the last row of a few letters' feet, where PrimaSans BT's outline gives
    one pixel more or less than Photon's bitmap) and 4 from rows 0 to 98 of
    `separator-settings.png`, divider included.
  - The nodes that are no items have the same header with the name read-only, the type's name the
    same, and no `Remove`: All Shelves (`Icon.wgti__001`, `This item describes your global
    settings.`), Workspace (no icon, no description, over its Font group, whose sample is the
    clock's in `clock-settings.png`, `Lazy brown cow jumped over the quick fox`), Shelf
    (`new_shelf`, `A shelf is a resizable container which is attached to the edge of a
    workspace.`, over the shelf's page) and New Item (`new_plugin`, `Please choose the type of this item.`, over the types'
    list). New Item's name field is where Photon takes the new item's name; it is read-only here.
    The spec's table says `Icon.wgti__001` for All Shelves, a 48×48 painted scene, but
    `settings-overview.png` shows the vase of `new_shelf` there: laid on the screenshot's face, it
    differs from the screenshot at (242,82) in 0 pixels (a tolerance of 30 on the channels' sum).
    muon follows the spec until the owner says otherwise.
  - A page that has a section strip anywhere in it, in whatever widget (Media's is a plain widget
    round two sections), is divided from the header by the first strip's own divider, so the black
    divider is not drawn.
- **Placement picture.** `icons/bin__shelf__cfg_shelf.wgtp__000.png` is the
  91×91 base, opaque, all four edges unlit; `001` to `008` are 14×65
  (vertical) and 65×14 (horizontal) edges laid over it, true colors. The
  unlit four (`002`, `004`, `006`, `008`) equal the base's bars to the
  pixel, at both ends (0 differing pixels), so only the lit ones draw:
  `005` left at (0,13), `001` right at (77,13), `007` top at (13,0), `003`
  bottom at (13,77). The groove runs on the inner side of each lit bar
  (`005` x 10-11, `001` x 2-3, `007` y 10-11, `003` y 2-3). `007` is `005`
  transposed to the pixel; `003` is `001` transposed but for its outer row
  (`92` and `83` for `a9`). Bottom is fixed by `settings-shelf.png`, where the
  picture at (30,149) is the base with `003` at (13,77) to within 7 per
  channel (5-6-5), nowhere more; left and right follow from the groove.
- **Grid.** Outline `00` on rows and columns 0, 13, 77, 90. Cells: corners
  12×12 at 1 and 78, bars 12×63, desktop 63×63 at (14,14).
- **Greys,** in face `d8` ± n: lit bevel +8 (`e0`), plate −12 (`cc`), dark
  −53 (`a3`) and −47 (`a9`), groove −70 (`92`), its lower end −85 (`83`),
  unlit fill −46 (`aa`).
- **Corner.** Plate; light top row and left column, dark bottom row and
  right column, the top-right pixel dark and the bottom-left light.
- **Unlit bar.** Fill −46; top row and left column −94 (`7a`) on a
  horizontal bar, −80 (`88`) on a vertical one.
- **Lit bar.** Plate, light on the first row and column, dark on the last
  column (`a3` on the left bar, `a9` on the right), `a9` on the last row, and
  a groove, a dark line (−70) and a light one beside it, in column 9 of the
  left bar and 1 of the right, ending in −85 and plate. The few corner
  pixels are in `litBar`.
- **Desktop.** Greys follow x+y mod 4: −56, −46, −48, −59 (`a0 aa a8 9d`)
  inside; first row and column −89 −95 −94 −97, second (from 15) −61 −46
  −56 −61, last row and column −81 −65 −69 −76. The four corner pixels
  and (15,15), (76,15), (15,76) are odd greys.
- **Miniature.** A browser window of 39×24 at (28,26): a 1 px frame (about
  `5e` above, `27` below), 2 title rows of inactive grey, a page of light
  greys; a shadow of 1 px at each side and 2 below. Four desktop icons:
  three in x 17-23, y 17-41, one in x 68-73, y 67-73.
- **muon's picture** (`src/settings/placement.cpp`) draws a top or bottom lit bar as the left or
  right one transposed, the bottom with −70 and −85 on its outer row. Rendered offscreen at scale 1
  on the default palette with each of the four edges lit, and compared pixel by pixel with the base
  under that edge's raster: 0 differing pixels outside the desktop, so the lit bar, the three unlit
  ones and the corners match. All four differ in the same 1210 pixels of the desktop: 1014 in the
  miniature's rectangle, the rest the icons, the shadow and the desktop's odd greys. The frame is
  the ink; the miniature is a window of outline, field and chrome, 39×24 at the same place, with no
  shadow or icons. An edge another shelf is on is the unlit bar under a 1 px checker of the face.
- **On the shelf's page.** In `settings-shelf.png` the Placement section is 147 px wide; the
  picture's left edge is 27 px from the section's and its top 13 under the strip. Options holds
  `Spacing:`, a spin box of 60 px like the Font group's Size.
- **Tree checked** by shooting muon on the default palette at scale 1 and rounding to 5-6-5: the
  rows All Shelves, Workspace, Shelf and Clock differ from the screenshot in no pixel but the rim's
  color, a closed node's triangle in none, a Separator row in one pixel of its text.
- To check: a node with no icon (Palette's) starts its text at the icon's place; nothing shows it.
- To check: Photon's ghost pattern. Its docs say an image is drawn with
  "the ghost bitmap as a transparency mask"; the pattern is not measured.

## Color selector

Measured on `colour-selector_palettes.png`, `colour-selector_patches.png` and
`colour-selector_patches-hls.png`, all on the color 0,0,101. They are 24-bit, 423×337: a frame of 5 px
and a 21-row title, so the client is 413×311 at (5,21). Coordinates below are the client's. Read
pixel by pixel with PIL dumps; muon's dialog (`src/settings/colorselector.cpp`) was then shot on a
private X server at scale 1 on the default palette and diffed with the client area.

- **Panel.** Three panes 31 rows tall, each the pane's flat bevel: the channels (203 wide), the well
  (188) and the dropper (22). Text fields 32×25 with the etch at x 25, 100 and 165, y 3; their
  labels, `Red:`, `Green:`, `Blue:`, in the 11 px font, end where the field's etch starts, the last
  ink row 18. Values right-aligned, 2 px above the fill's middle (as the item header's name). The
  well is 4 px in from its pane: etch, outline, the color less 20 on its top row and left column,
  then the color; no light edge. The dropper is the pane itself, its 16×19 icon centred.
- **Below,** one outline 413×280 parted by outline rows at y 57 and 277: a well (sunk `c0`, its top
  row and left column `ac`) of 25 rows under the tabs, the tabs' pane (219 rows, flat bevel), and a
  32-row well holding Cancel and Ok, 52×27 with their etch, 2 px apart and from the right, under
  the well's dark row and 2 more: the settings window's well.
- **Tabs.** 21 rows over the pane's outline, the first at x 5. Palettes and Patches are both 72
  wide, the second 61 to the right, so they overlap by 11; the unselected tab is drawn first. Its
  outline: the top row from 1 px in to 23 short of the right edge (no corner pixel), the left
  column, and a 45° slant over the last 22 columns, a pixel a row and two at each end. Light, the
  base+20, on the first row and the second column; under the slant, the slant moved down a row, half
  light and half base (`e2` on `d8`; Photon's unselected tab shows `d0` where that gives `d1`).
  Unselected the base is the face−17 (`c7`) and the text half ink, half base (`63`). Selected, the
  face and ink, and its fill runs 2 rows on, over the pane's outline and top bevel, from 2 px in to
  its right edge. Text 4 px in, the last ink row 14 under the top. muon sizes a tab by its text's
  advance + 23 (Qt gives 49 for both names where Photon's ink is 47). Diffed: 3 pixels differ, in
  glyphs.
- **Palettes.** `photon/picker.pal`, Photon's `/usr/photon/palette/picker.pal` copied as-is (1024
  bytes: blue, green, red, spare; index = row·16 + column). The grid fills the pane 3 px in: an
  etched box 403×211, cells 24×12 on a 25×13 pitch with `333333` lines between them and the
  outline after the last. A cell: its top row and left column the color+20, clamped; the row and
  column inside those (lit+color)/2−1, rounded down; then the color. Diffed: no pixel differs but
  the etch's white, `de` where Photon shows `dd`.
- **The mark.** The marked cell grows 2 px right and down over the lines to 26×14: its top row and
  left column (lit+color)/2−1, the color, then on its right and bottom (dark+color)/2−1, the
  color−20 and black, the dark winning both corners; a shadow of black at 64/256, 2 px wide past
  the right edge (to a row under the bottom) and 2 rows under the bottom (to a column past the
  right). The screenshot marks cell 0 though 0,0,101 is not in picker.pal; muon marks the cell
  whose color is current. With cell 0's color muon's grid differs from the screenshot by 1 in one
  channel on 72 shadow pixels (Qt's blend), nowhere more.
- **Patches.** `Patch Style:` and its combo centred 3 px under the pane's top. 5 rows below, the
  slider (15 wide) and, 5 px right of it, the plane, both to 3 px from the pane's edges (179 rows).
  The plane: the rim (light corners), the outline, 379×175 of color. The slider's rim, unlike the
  plane's, is dark at both corners and in 5 rows from each end; then the outline and 11×165 of
  gradient. The thumb, 15×11: outline, a raised bevel (light corners), a sunk one (dark corners),
  9×5 of the current color. It travels all 179 rows, 168 places, measured from the bottom and
  rounded down: blue 101 puts its top 102 rows under the slider's top (`⌊101·168/255⌋` = 66 up).
  The ring, 11×11 round the point: a black edge, white inside it, then the current color; clipped
  to the plane.
- **Axes,** read off the gradients. RGB: red across (0 at the left), green up, blue on the slider
  (255 at the top). HLS: hue across, red at both ends, yellow at a sixth, green at a third (x 158 of
  32 to 410 in the image), blue at two thirds (284); lightness up; saturation on the slider (1 at
  the top). Photon rounds down (red = ⌊255·x/378⌋, green = ⌊255·y/174⌋); muon rounds to nearest.
  Diffed: the RGB slider, thumb and plane differ from Photon's by no more than 6 in any pixel; the
  HLS ring is 1 px right of Photon's (x 284 for 283), whose hue for 0,0,101 is a hair under 240°.
- **Wells on a page** (`settings-taskbar.png`, 5-6-5): 44×22 with the etch, the same edges as the
  dialog's well; the label 6 px after the etch, its last ink row 15 under the well's top.
- **Not as Photon's yet:** Cancel, Ok and the combo are Fusion's, until the chunk that draws them;
  Photon's combo is 50×27, too narrow for Fusion's `RGB`, and Fusion puts the combo's text and its
  label 2 rows under Photon's. Photon underlines the O of Ok. A text field's bevel is field−50
  (`c2`) where this screenshot shows `c0`. The dropper's icon is the theme's `color-picker` until
  Photon's.

## Fonts and icons

- **Fonts.** `TextFont`, `MenuFont`, `TitleFont` and `BalloonFont` are
  PrimaSans BT; `FixedFont` is PrimaSans Mono BT (`font_repository/fontmap`;
  muon ships the files in `fonts/`). Sizes are points at 96 dpi,
  unsmoothed and fully hinted: `TextFont08`, the shelf's font, is 11 px.
  Group names are bold. The config stores the alias, so changing a desktop
  font moves every item that uses it.
- **No kerning.** Photon's text is unkerned, so `paint::font` turns it off.
  In `sidepanel-top.png` the clock's "Tue-24" has the T's bar ending at
  x 31 and the u's stem at x 33; PrimaSans BT's kern table pulls "Tu" in by
  311/2048 em, 2 px at 11 px. A scratch program drew the string in the
  shipped font (11 px, no antialiasing, full hinting): unkerned matches the
  screenshot pixel for pixel, kerned has the u at x 31. The mono fonts have no
  kern table, and "ay" in the bold "CD Player" kerns by under half a pixel, so
  no other screenshot tells the two apart. In the golden panel only
  "Terminal" moves ("Te", 2 px): 150 pixels, all glyph positions.
- **Icons.**
  - `icons/warning.png`, the triangle on an item cut off the end of the shelf, is the 15×14 content
    of `docs/research/qnx-vm/usr/share/icons/topics/warning_symbol.gif` (24×18) at (2,2) of 18×17, made with
    `magick "warning_symbol.gif[0]" -trim +repage -background none -gravity northwest -splice 2x2
    -extent 18x17`; its content differs from the gif's in 0 pixels. No screenshot shows one in the
    tree, so its place is only fitted to the shelf icon's bottom row.
  - `icons/plug.png`, the plain plug that stands for a type with no icon of its
    own, is `docs/research/qnx-vm/usr/share/icons/topics/plug.gif` (24×18) converted with
    `magick plug.gif plug.png`; `magick compare -metric AE` between the two
    gives 0 differing pixels, and the corners stay transparent. The item page
    shows it unscaled in a 32×32 cell.
  - `new_shelf` and `new_world` (the same picture, 0 differing pixels) are opaque, with Photon's
    face `d9` baked in, so on another face they show as a square. The face is now transparent,
    flood-filled from the corners (872 of its 1886 pixels, none left over). Its shadow and the
    anti-aliased edge of the outline, black over `d9` as grey pixels from `60` up joined to the
    face, are black with the alpha that gives the same grey on `d9` (0 pixels differ by over 1%
    from the old picture on `d9`); on `c2`, `f0` and `70` they show no light streaks, which the
    old greys (above `c2`) left. The other shipped tree and large icons have transparent corners;
    `Icon.wgti__001` and `bin__phplay__Icon.wgti__000` are painted 48×48 scenes in a dark frame,
    opaque as drawn.
  - The settings tree uses eight 18×17 icons, and each page has a 34×48 or
    41×46 picture.
  - Launchers and task buttons show each program's own icon, 24×18 or
    48×48.
  - Small icons are pixel art: a 1 px black outline, light from the upper
    left, about three tones per hue, almost no dithering, a flat grey shadow
    lower right. The 48×48 ones are painted scenes.
