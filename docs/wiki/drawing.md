# Drawing

The rules every item keeps. Painters live in `src/paint/`; `jian
--render-sheet` draws them all. Rejected looks are in decisions.md.

- **Inset.** Slots run from the screen edge to the ridge. Each docked item
  sits in a raised 1 px box (face ±`edge`, the top-right and bottom-left
  pixels dark), and its widget is the slot less that box, unless it asks for
  none (`wantsBox`): the separator is the whole slot. Content stands 6 px in
  from the widget's edge: wells, buttons, text, tray icons. What runs the
  full width (task rows, the pinned strip) keeps its content to the same
  inset. Text after an icon starts at 28 px: 6, the 16 px icon, 6. An item
  keeps no room of its own above or below its content; the shelf's spacing
  is that room.
- **Three edges.** Raised is something to press: a button, a task row or
  tile, a slider's thumb. Sunk holds content or a value: World View, the
  cover, a thumbnail, the trackbar, the volume groove. The rule parts items
  when there is spacing; with none the boxes abut, the lower one's light row
  on the upper one's dark row. The separator is the one sunk thing that
  holds nothing.
- **Brightness follows importance.** The focused task is the brightest face.
  No white fields: a field is for typing, and the shelf has nothing to type
  into. A button's face runs from a top to a bottom tone the palette holds,
  both +1 by default; a +3 to -3 gradient under text read worse.
- **Fonts.** Photon's own, shipped in `fonts/` whatever the desktop sets:
  PrimaSans BT at 11 px (Photon's `TextFont08`), the clock in PrimaSansMono
  BT, both unsmoothed and fully hinted. Text is regular; the focused task
  and the time are semibold. Sized in pixels, so a scale of 2 draws a real
  22 px font rather than an 11 px one enlarged.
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
- **Task row**: a slat, lit along its top in its face's tone +3 and shaded
  along its bottom in -3, held within the ramp. Face 0, -1 minimized, +2
  under the pointer. Rows touch, no side edges. Focused: face +2, shading
  reversed, title semibold.
- **Tile**: a row's faces and shading on all four sides, the left as the
  top and the right as the bottom. A tile less than twice as wide as tall
  is its icon alone, three quarters of its height, title as tooltip. Icons
  are decoded nearest 128 px so tiles scale down.
- **Thumbnail**: a sunk trough 6 px in from each side and the slat's bottom,
  inside its row's slat.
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
