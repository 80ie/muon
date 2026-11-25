# Drawing

The rules every item keeps. Painters live in `src/paint/`; `jian
--render-sheet` draws them all. Rejected looks are in decisions.md.

- **Inset.** Slots run from the screen edge to the ridge. Each docked item
  sits in a raised 1 px box (face ±`edge`, the top-right and bottom-left
  pixels dark), and its widget is the slot less that box, unless it asks for
  none (`wantsBox`): the separator is the whole slot. Content stands 6 px in
  from the widget's edge: wells, buttons, text, tray icons. Task buttons
  stand 1 px in, as Photon's, and their icons 5 px in. An item keeps no
  room of its own above or below its content; the shelf's spacing is that
  room, bar the pixel of face round the task buttons.
- **Three edges.** Raised is something to press: a button, a task button,
  a slider's thumb. Sunk holds content or a value: World View, the cover,
  the trackbar, the volume groove. The rule parts items when there is
  spacing; with none the boxes abut, the lower one's light row on the
  upper one's dark row. The separator is the one sunk thing that holds
  nothing.
- **Brightness follows importance.** The focused task is the brightest face,
  the palette's active color; a minimized one is no dimmer than the rest.
  No white fields: a field is for typing, and the shelf has nothing to type
  into. A button's face runs from a top to a bottom tone the palette holds,
  both +1 by default; a +3 to -3 gradient under text read worse.
- **Fonts.** Photon's own, shipped in `fonts/` whatever the desktop sets:
  PrimaSans BT at 11 px (Photon's `TextFont08`), the clock's included;
  PrimaSansMono BT is for the CD Player's display. Both are unsmoothed and
  fully hinted. Text is regular, never semibold. Sized in pixels, so a scale
  of 2 draws a real 22 px font rather than an 11 px one enlarged.
- **Light.** From the upper left on every shelf, whichever side it is
  docked to, as Photon's (photon-look.md): top and left edges lit, bottom
  and right shaded. The side moves the frame to the shelf's inner edge;
  its tones keep their order, left to right.

## Specifics

- **Ridge**: `frameWidth` (6) columns on the shelf's inner edge: outline,
  face+`edge`, face, face, face-`edge`, outline, left to right on either side.
- **Rule**: three rows, tones -4, -3, +2, flush with the face, between items
  only when `spacing` is above 0: `spacing` px of face above and below (0 to
  20, default 0). None above the first item or below the last. Tasks take no
  spacing: rows and strip run to the rule. Nor do they take spare room; they
  keep their natural height and shrink only when short of it.
- **Separator**: the whole slot, no box, as tall as the room the shelf has
  left, none when there is none (it shrinks first). Row 0 and the last row
  are the outline; row 1 and column 0, down to the last row but one, are
  the sunk base -`edge`; the rest is the sunk base. No light edge. Too short
  for that, it keeps its top rows: under 3 rows there is no bottom outline.
  With no separator the spare room is plain face at the shelf's end.
- **Clock**: the text font, ink on face, in the C locale. The first format
  of the list whose every line is no wider than the widget, each line
  centred; none fits, nothing is drawn. One line is 21 px tall, capitals on
  rows 6 to 13; each line more adds the font's line spacing. Checked: ink
  on rows 7 to 14 of the box in the render and in `sidepanel-top.png`.
- **Task button**: the widget's width less 2, 22 px tall, 1 px of face
  above each and below the last. Two rings, the outer sunk and the inner
  raised, face -`edge` and +`edge`, the top-right and bottom-left pixels in
  the bottom and right tone; the fill is flat face. Focused: the inner ring
  is an ink outline with active -`edge` inside it along the top and left,
  the fill active, the icon 1 px right. Minimized: drawn as unfocused, plus
  a 4x4 triangle in glyph -32 in the lower right, its corner 4 px in. No
  hover look.
- **Task icon**: the largest of the program's own that fits 24x18 in screen
  pixels, drawn as it is, centred in a slot at (5, 1); scaled down only
  when none fits. The title starts at 33 in ink, cut with three dots 4 px
  clear of the inner ring, and shows as a tooltip only when cut.
- **Tile**: a task button, 1 px from the next. A tile less than twice as
  wide as tall is its icon alone, in a box three quarters of its height,
  and its title is the tooltip. Icons are chosen as in a row, for that box.
- **Thumbnail**: a 1 px outline box 5 px in from each side and 1 px under
  the title row, 8 px above the button's bottom; the button grows to hold
  it, and the minimized mark sits below the box.
- **Trackbar**: Qt's Windows-style progress bar whatever the desktop style,
  chunks 5 px wide in fill, frame sunk in tones -4 and +4, lit from the top
  left. At 16 px tall chunks are 10 tall.
- **Sound**: speaker at 6 px, groove from 28, running to 6 px from the far
  edge, a scale of five marks. Muted, the icon is drawn faded.
- **Edit-mode bar** (going away): 20 px raised bar with a grip, the name,
  pop-out and remove buttons; the rest of the slot veiled with face at 60%.
- **Python shelf's group header**, the model for titlebars: 20 px, a toggle
  cell in a lighter tone with a − or + made of 6x2 bars, the label on a
  lighter face, an etched divider along the bottom (`photon.py`
  `group_header`).
