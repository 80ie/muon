# Drawing

The rules every item keeps. Painters live in `src/paint/`; `jian
--render-sheet` draws them all. Rejected looks are in decisions.md.

- **Inset.** Content stands 6 px in from the screen edge and from the frame:
  wells, buttons, text, tray icons. What runs the full width (the rule, task
  rows, the pinned strip) keeps its content to the same inset. Text after an
  icon starts at 28 px: 6, the 16 px icon, 6. An item keeps no room of its
  own above or below its content; the shelf's spacing is that room.
- **Three edges.** Raised is something to press: a button, a task row or
  tile, a slider's thumb. Sunk holds content or a value: World View, the
  cover, a thumbnail, the trackbar, the volume groove. The rule parts items.
  The separator's inset shadow (plugins/separator.md) is the one sunk thing
  that holds nothing.
- **Brightness follows importance.** The focused task is the brightest face.
  No white fields: a field is for typing, and the shelf has nothing to type
  into. A button's face runs from a top to a bottom tone the palette holds,
  both +1 by default; a +3 to -3 gradient under text read worse.
- **Weight.** Text is regular whatever the desktop's weight; the focused
  task and the time are semibold. Text is the desktop font's family at
  10 pt, whatever size the desktop sets, as `photon.py` drew it; the clock
  takes the fixed-pitch family.
- **Light.** From above, and on side shelves from the desktop's side too: a
  shelf docked left is lit from the upper right. Horizontal edges look the
  same either way; on vertical ones the lit and shaded edges swap, and an
  etched line's light half moves across. Items, popped out or not, and the
  edit overlay are told where the light comes from. The rule and the
  trackbar's frame ignore the side.

## Specifics

- **Rule**: three rows, tones -4, -3, +2, flush with the face, `spacing` px
  of face above and below (0 to 20, default 10). None above the first item
  or below the last. Tasks take no spacing: rows and strip run to the rule.
- **Task row**: a slat, lit along its top in its face's tone +3 and shaded
  along its bottom in -3, held within the ramp. Face 0, -1 minimized, +2
  under the pointer. Rows touch, no side edges. Focused: face +2, shading
  reversed, title semibold.
- **Tile**: a row's faces and shading on all four sides, lit from the light's
  side. A tile less than twice as wide as tall is its icon alone, three
  quarters of its height, title as tooltip. Icons are decoded nearest 128 px
  so tiles scale down.
- **Thumbnail**: a sunk trough 6 px in from each side and the slat's bottom,
  inside its row's slat.
- **Trackbar**: Qt's Windows-style progress bar whatever the desktop style,
  chunks 5 px wide in fill, frame sunk in tones -4 and +4, lit from the top
  left on either side. At 16 px tall chunks are 10 tall.
- **Sound**: speaker at 6 px, groove from 28, running to 6 px from the far
  edge, a scale of five marks. Muted, the icon is drawn faded.
- **Edit-mode bar** (going away): 20 px raised bar with a grip, the name,
  pop-out and remove buttons; the rest of the slot veiled with face at 60%.
- **Python shelf's group header**, the model for titlebars: 20 px, a toggle
  cell in a lighter tone with a − or + made of 6x2 bars, the label on a
  lighter face, an etched divider along the bottom (`photon.py`
  `group_header`).
