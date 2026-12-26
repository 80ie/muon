# Drawing

The rules every item keeps. Painters live in `src/paint/`; `muon
--render-sheet` draws them all. Rejected looks are in decisions.md.

- **Inset.** Slots run from the screen edge to the ridge. Each docked item
  sits in a raised 1 px box (face ±`edge`, the top-right and bottom-left
  pixels dark), and its widget is the slot less that box, unless it asks for
  none (`wantsBox`): the separator and World View (not with the pager) are the
  whole slot. Content stands 6 px in
  from the widget's edge: wells, buttons, text, tray icons. Task buttons
  stand 1 px in, as Photon's, and their icons 5 px in. An item's `padding`
  adds that many rows of face above and below its widget, in its slot (0
  by default; Separator and popped-out windows ignore it). The shelf's
  spacing is otherwise that room, bar the pixel of face round the task
  buttons. `PanelTest::paddingSurroundsOnlyTheDockedWidget` checks the
  geometry and pop-out; `SettingsWindowTest` checks the control and Cancel.
- **Three edges.** Raised is something to press: a button, a task button,
  a slider's thumb. Sunk holds content or a value: World View, the cover,
  the trackbar, the volume groove. The rule parts items when there is
  spacing; with none the boxes abut, the lower one's light row on the
  upper one's dark row. The separator is the one sunk thing that holds
  nothing.
- **Brightness follows importance.** The focused task is the brightest face,
  the palette's active color; a minimized one is no dimmer than the rest.
  No white fields: a field is for typing, and the shelf has nothing to type
  into. A button's face runs from face +`button` to face -`button`; a +3 to
  -3 tone gradient under text read worse.
- **Fonts.** Each item's font is `paint::FontParts` laid over the workspace's
  font with `paint::filled`, so an item whose parts are all Default draws in
  it. The workspace's defaults to Photon's own, shipped in `fonts/` whatever
  the desktop sets: PrimaSans BT, Roman, 8 pt (`TextFont08`). Photon's CD
  Player drew in PrimaSansMono BT; media now starts on the workspace's font
  like every item, and the mono font stays the measure its display field
  grows from.
  Text is regular, never semibold. Points are pixels as at 96 dpi,
  `qRound(points * 96 / 72)`, 8 pt being 11 px, and set as pixels so that a
  scale of 2 draws a real 22 px font. Quality: Plain is `NoAntialias` and full
  hinting, Photon's; Smooth `PreferAntialias`; Desktop Qt's defaults, which
  follow fontconfig. `Text` and `Fixed` are kept as written and become the
  desktop's general and fixed families when the `QFont` is made. A style
  becomes the weight and slant `QFontDatabase::font()` gives it, and the
  style name is cleared: Qt did not match the added fonts' Bold Oblique by
  name, a style name outranks `setBold()` (media's `<b>`), and left unset a
  widget's font takes the desktop's (`font_test`). Qt lists PrimaSans BT as
  Roman, Oblique, Bold and Bold Oblique, PrimaSansMono BT as Roman and Bold;
  the panel render is unchanged.
- **Windows.** `main` sets Fusion and `widgetPalette` (the palette follows
  `PaletteEditor::liveChanged`) for every window, so the desktop's style and colors do not show.
  Its font does, in the settings with their dialogs and menus, and in tooltips. `Panel` and
  `ShelfWidget` set `paint::textFont()` for themselves, and the shelf's menu takes the panel's.
  qt6ct (`QT_QPA_PLATFORMTHEME`) sets its font and a style sheet from a queued call after
  the `QApplication` exists, and a style sheet pins a widget's font at its creation (seen on an
  `Xvfb` with the owner's `~/.config/qt6ct`, `muon --settings` against a running panel). So `main`
  first delivers the queued calls (`sendPostedEvents` for `QEvent::MetaCall`), then clears the
  sheet and sets its style. The settings are laid out for the font of that moment, so a new one
  wants muon started again.
  `QApplication::setDesktopSettingsAware(false)` also keeps qt6ct out but drops its icon theme
  (`QIcon::themeName()` gave `hicolor` for `Haiku`), and the panel's icons come from the theme.
- **Light.** From the upper left on every shelf, whichever side it is
  docked to, as Photon's (photon-look.md): top and left edges lit, bottom
  and right shaded. The side moves the frame to the shelf's inner edge;
  its tones keep their order, left to right.

## Specifics

- **Ridge**: `frameWidth` (6) columns on the shelf's inner edge: outline,
  face+`edge`, face, face, face-`edge`, outline, left to right on either side,
  and in 6 rows top to bottom on a top or bottom shelf alike.
- **Rule**: three rows, tones -4, -3, +2, flush with the face, between items
  only when `spacing` is above 0: `spacing` px of face above and below (0 to
  20, default 0). None above the first item or below the last. Tasks take no
  spacing: rows and strip run to the rule. Nor do they take spare room; they
  keep their natural height and shrink only when short of it. In a row the
  rule stands, the same three tones from left to right, so that it is lit
  from the upper left too.
- **Separator**: the whole slot, no box, as tall as the room the shelf has
  left, none when there is none (it shrinks first). Row 0 and the last row
  are the outline; row 1 and the column on the inner side, down to the last
  row but one, are the sunk base -`edge`; the rest is the sunk base. The
  inner column is the left one on a right-hand shelf and the right one on a
  left-hand shelf; Photon's is always the left one (photon-look.md). No light
  edge. Too short for that, it keeps its top rows: under 3 rows there is no
  bottom outline. In a row all of it is transposed: on a bottom shelf as on a
  right-hand one (dark row on the inner side, at the top), on a top shelf as
  on a left-hand one.
  With no separator the spare room is plain face at the shelf's end.
- **Clock**: a stack of lines, ink on face, each a strftime format in a font of its own
  (`ClockLine`), by default the workspace's. Codes go through `strftime_l` in the C locale
  (`formatted`), since QApplication sets the user's; `QDateTime`'s own formats have no week
  number and need quotes round plain text. A line wider than the clock wraps at its spaces, and a
  word still too wide is cut with dots. The default is Photon's `Tue-24 09:17PM`; Photon's
  fallbacks for a narrow shelf (`hh:mm AP`, `HH:mm`) are gone, since muon cannot know what to drop
  from a user's format.
  A row is as tall as its font; together they stand in 21 px, more for a bigger font or more rows,
  one 8 pt line with its capitals on rows 6 to 13 (`clockLayout`). Checked: ink on rows 7 to
  14 of the box in the render and in `sidepanel-top.png`.
  In a row (`clockRow`) the lines lie side by side, unwrapped, 8 px apart, 5 px of face at each
  end, each with its capitals centred in the height; an empty line takes no room. Its width is
  what the texts take. Checked in a render at 26 and 52 px of shelf: the capitals are on
  Photon's rows.
  The clock ticks each second when a line changes within a minute (`showsSeconds` formats two times
  a second apart, so `%T` and `%s` count too), each minute otherwise.
  Settings page: Display Options (`ClockField` and Insert) beside Font Style & Size, which is the
  cursor's line's. In the field a code is one object character drawn as a tile, and a line's font is
  a property of its text block, so it moves, splits and undoes with the line. A typed code becomes
  a tile in the key handler, not on `textChanged`, where an undo would make it a tile again. The
  menu shows a part's forms at 9 March, 16:05, when `03`, `3` and `Mar` all differ.
- **World View** (not the pager): the whole slot, a pane as tall as its grid
  needs. Pane: a raised 1 px box in `sunk` ±`edge` (corners dark) on `sunk`.
  Inside it, from the top left: 2 px of `sunk`, the rim (face −`button` on
  top and left, +`button` on bottom and right, the corners light), the
  `outline`, then the lattice; on the right and bottom the same in reverse
  with 3 px of `sunk`. So the lattice starts at (5,5) and the pane takes 11
  more than the grid.
  - Cells are square: side ⌊(width − 11 − (columns + 1)) / columns⌋, at least
    1, whatever the screen's shape (38 at 129 wide, 3x3, as Photon's; 46 at
    154). The grid stands in the middle of any room left over. Height =
    rows × side + rows + 12.
  - Lattice 1 px between and round the cells. Cells `desk`. The page holding
    the middle of the viewport is `currentDesk`; a viewport on a page is
    outlined 1 px in `outline` on its cell's edge, one between pages by the
    rectangle it covers in pixels.
  - Windows: the current desk's and sticky ones, not minimized, not skipping
    the taskbar, bottom to top in `_NET_CLIENT_LIST_STACKING` (the rest first,
    in list order). Place in the desktop = root + viewport, scaled by
    (side − 2) / page onto the inside of a cell, the ring of 1 px round it
    left clear, so one window runs on over the lattice from page to page;
    clipped to the grid.
  - A window's parts: 1 px border `outline`, 1 px rim `window`, a title row
    1 px tall at `window` −40, the body +40; unfocused, each color a quarter
    mixed into `desk` and the border half. Too small, it keeps what fits: the
    border alone under 3 wide or tall, with the rim under 5, and at 5 tall
    the title row without a body.
  - Frames (`frames`: `always`, `never`, `size`, default `size`; Photon's `Display windows
    frames`, from the decompile of `worldview.so`): Never draws no windows; By size draws
    none while a cell's side is under 18 (`WorldLayout::cell`); Always draws them. Only
    muon's drawing has it.
  - Icons (`icons`, default on): a 16 px icon centred in the window's body (inside the rim,
    under the title row), drawn only where the body holds all of it, as it is whether the
    window is focused or not. Chosen as a task's icon is (`iconImage`, theme icons only where
    the window's own do not reach) at the device pixel ratio, and looked up when the world or
    the clients change, kept by window id, never in a paint. FvwmPager 1.1.5 crops an icon
    that does not fit; muon skips it.
  - Pressing a cell sends `GotoPage column row` (0-based, verified in the
    rig); the lattice line to a cell's left and above belongs to it.
  - The middle button, where windows are drawn, takes the topmost window whose
    drawing, clipped to the grid, holds the press (`worldWindowAt`). Once the
    pointer has moved 3 px either way, the window is drawn over the rest, as far
    from its place as the pointer has come, still clipped to the grid, its place
    left empty. Released on the grid it is moved there, on the bevel it stays,
    and dragged out of the widget it goes to fvwm (fvwm.md).
  - A drop moves the window by the desktop points under the pointer at release
    and at press, apart (`worldPoint`): a pixel inside a cell stands for the
    first point `worldArea` draws there, the ring and lattice between two cells
    for the edge of the page, so a drag of a cell is a page. Rejected: one scale
    of page / (side − 2), under which a cell's stride at 129 wide is 1733 px of
    a 1600 px page, and a window near a page's right edge dragged a cell lands
    two pages over.
  - Compared pixel for pixel with the pane in `sidepanel-top.png` (129 wide,
    first page current, one unfocused window 14x7): equal after 5-6-5
    rounding but 20 pixels, the unfocused body's red, one step off with the
    default `desk` (`c4c5b0`). Every pixel matches with its red at `c0` to
    `c2`, which the screenshot cannot tell from `c4`.
- **Task button**: the widget's width less 2, `taskHeight` tall (24 by
  default, at least 22, Photon's), 1 px of face above each and below the
  last. A title font taller than Photon's grows the button by the difference
  (`boxHeight`), and the rows and thumbnails follow. Two rings, the outer
  sunk and the inner raised, face -`edge` and +`edge`, the top-right and
  bottom-left pixels in the bottom and right tone; the fill is flat face.
  Focused: the inner ring is an ink outline with active -`edge` inside it
  along the top and left, the fill active, the icon 1 px right. Minimized:
  drawn as unfocused, plus a 4x4 triangle in glyph -32 in the lower right,
  its corner 4 px in. No hover look.
- **Task icon**: the largest of the program's own that fits 24x18 in screen
  pixels, drawn as it is, centred in a slot at (5, 1), lowered by half what
  a button taller than Photon's 22 adds, so a taller row centres it; scaled
  down only when none fits. If none of its own is as wide or as tall as the
  slot, the theme icon (x11.md, Task icons) is rendered to fit instead. The
  title starts at 33 in ink, in the item's title font, cut with three dots 4
  px clear of the inner ring, and shows as a tooltip only when cut. Rows and
  tiles both draw it in that font.
- **Tile**: a task button `tile` tall (32 by default, 22 to 136), 1 px from
  the next. A tile less than twice as wide as tall is its icon alone, in a
  box three quarters of its height, and its title is the tooltip. Icons are
  chosen as in a row, for that box.
- **Thumbnail**: a 1 px outline box 5 px in from each side and 1 px under
  the title row, 8 px above the button's bottom; the button grows to hold
  it, and the minimized mark sits below the box.
- **Tasks in a row** (a top or bottom shelf; `taskrow`, sizes inside the
  item's box): a button is 22 tall, grown only by a taller title font, not by
  `taskHeight`. rows = max(1, (height - 1) / (button + 1)), the first at y 1,
  1 px apart, what is left over under the last: a 32 px shelf gives 24 and one
  row, 58 gives 50 and two, 84 gives 76 and three. Pinned tiles come first, at
  x 1, then the other windows, 1 px between any two and both filled down each
  column first. A button is min(125, room / cols - 1) wide, room being the
  width right of the tiles less the first pixel; no scrolling and no least
  width. With no room for the three dots it shows its icon alone, centred, and
  nothing draws outside a button.
  - Tiles span the rows' band, rows * (button + 1) - 1, in
    max(1, (band + 1) / (tile + 1)) rows that share it exactly, each square.
    Where they share it unevenly (33 and 34 at three rows) a tile column is as
    wide as the taller.
  - Natural width: 1 + tile columns * (tile + 1) + cols * 126. Minimum: the
    tiles and one button of 34, the icon slot with its margins. With no
    windows it is 1, the box round one column of face.
  - No captures: a minimized window is a button with its mark, and keeps its
    place in the opening order, where a column puts it last.
  - Against `taskbar.png` and `double-taskbar2.png`, pixel columns and rows of a
    one-row render at 26 and a two-row one at 52 (bevels, pitch 126, the box's
    top) match, but that the two rows leave 4 px under them, not 3: Photon's
    shelf there is 1 px thinner (57).
- **Text field** (`paint::textField`): Photon's display, outside in: an etch
  (black 20/255 on top and left, white 40/255 on bottom and right, the
  top-right and bottom-left pixels left alone), the outline, a bevel of
  field -`edge` on top and left only, the field base as fill. Painters take
  the whole rect, etch included.
- **Etched button** (`paint::etchedButton`): the same etch and outline, a
  bevel of face ±`bevel`, its top-right and bottom-left pixels dark, and a
  face running from face +`button` on its first row to face -`button` on its
  last. Pressed swaps bevel and face.
- **Media**: Photon's CD Player, in 1 px of margin above, 2 px each side and
  2 px below.
  - Display: a text field `width - 4` wide and 21 tall, grown by
    `paint::boxHeight` for the item's font; a second under it, 1 px apart,
    when the subtitle gives text. Both fields are in that one font, the
    workspace's by default, and so as tall as each other. The 21 is Photon's
    for PrimaSansMono BT 8 pt, which `boxHeight` measures against; PrimaSans
    BT 8 pt is no taller, so the fields kept their height when media left
    the mono font (the panel render moved only in the fields' text). The text is in ink, its
    origin 2 px in (the first glyph's ink lands 3 in) and the baseline at
    `(height + capHeight) / 2` from the field's top, clipped to the fill. Text
    whose advance, runs in their own styles, is at most the field's width less
    4 (the origin and the 2 px the fill ends short) is drawn as it is, at the
    left, centred, or against the mirrored right inset as `Alignment` chooses
    (Left by default); at exactly the available width all three coincide.
    `MediaLayoutTest::textAlignment` checks those origins, and
    `MediaTest::alignmentCanBeChosen` the setting and repaint. Longer text
    scrolls from the left whatever the alignment, a character every 500 ms,
    through
    `t ...   t ...   t ...  ` (the last with two spaces), t being the
    format's text, or `CD Player` with no track. Photon scrolls always, muon
    only what does not fit. That is decided again when the item resizes or
    the track or settings change, and the 500 ms timer runs only while a
    shown field scrolls. Bold and italic runs survive the rotation, and set
    bold and italic on the font's style without taking a bold style off.
  - Cover: when there is art, in its well as wide as the fields, 1 px under
    them.
  - Buttons: four, no gap, 1 px under what is above, centred with the odd
    pixel on the left. The row is `Button width` (75 %) of the field's width,
    so each is `qRound(share / 100 * field / 4)` wide, and
    `qRound(share / 100 * its width)` tall for `Button height` (75 %). At
    width 127 the field is 123 and the defaults give Photon's 23x17, 18 px
    in (`MediaLayoutTest::photonsItem`); a wider item grows them. Glyphs are
    Photon's bitmaps (`#` is ink) centred in the face inside the bevel,
    floored: rewind and fast-forward 8x7, stop 6x6, play 4x7, pause 5x7 with
    its last row blank. Pressed, the glyph moves 1 px down and right;
    disabled, it is tone -4.
  - Checked against `plugin_cdplayer-sound.png` at width 127 (a 135 px
    shelf): every pixel of the box, field, buttons and glyphs equals the
    screenshot after 5-6-5 rounding; the buttons' face takes Photon's
    gradient (photon-look.md), as Qt's linear ramp was a step off on four
    rows. In the text, `r` and `.` sit 1 and 2 px
    further right than in Photon; the other glyphs and the advance of 7
    match. The screenshot is at rotation 32 of `CD Player`, so it shows
    `CD Player ...  CD`. To check: whether Photon's TrueType hinting moves
    those two glyphs; Qt's FreeType takes no interpreter setting from the
    environment.
- **Trackbar**: off unless the setting is on; then below the buttons, 6 px
  under them, 6 px in from each side, the times 2 px under it. Qt's
  Windows-style progress bar whatever the desktop style, chunks 5 px wide in
  fill, frame sunk in tones -4 and +4, lit from the top left. At 16 px tall
  chunks are 10 tall.
- **Sound**: Photon's Volume, 22 px tall at the default icon size: 2 px above
  and below the slider, 3 px in at the right. The icon size (`sound/iconSize`,
  16 to 48, default 16) is the speaker's height and the outputs' icons'; the
  rest is as below at 16.
  - Speaker: Photon's 14×16 image at (3,2), the muted one without waves,
    scaled to the icon size by `drawPixmap` into the layout's rect, which has
    no smoothing, so nearest neighbour: width round(14 × size / 16), so 21 at
    24 and 42 at 48, some columns twice as wide as others where the ratio is
    not whole. At 16 it is the image's own pixels, and at a scale it is scaled
    sharp. An output's own icon is size × size, centred in that rect and,
    having no muted image, drawn faded when muted; `QIcon::pixmap` does not
    scale a raster file up, so one smaller than the size is drawn small.
  - Height: 2 + the taller of the icon and the slider (18) + 2. The slider
    stays at the top until the icon is taller than it, then sits on the icon's
    middle (top 2 + (size - 18) / 2).
  - Slider: from the speaker's right edge + 4 (x 21 at 16, 28 at 24, 49 at 48)
    to 3 px short of the far edge (at least 40 wide), 18
    tall: the handle is 11×18, the thumb (`paint::thumb`) its upper left
    10×17 and the shadow the rest, so the thumb's left runs over the slider's
    width less 11. The press that sets the volume is any in the widget at or right
    of the slider's left. A bigger icon moves the slider's start right and its
    end stays.
  - Checked in the canned render at sizes 16, 24 and 48: at 16 the panel is
    pixel for pixel the golden; the speaker region holds no color the 16 one
    lacks (nearest neighbour, no blending); the slider's right end is where
    it was, and its middle is the icon's.
  - Thumb: on the base face +`thumbLift` (4; Photon's slider color is `dc`):
    the outline, a bevel of base ±`button` with its top-right and
    bottom-left pixels light, a face running from base +`button` to
    base -`button` by Photon's gradient (photon-look.md), and a 64/256 black
    shadow on the right and bottom of the handle.
  - Groove (`paint::groove`): 95 wide at x 25, five rows from y 8: three
    translucent greys, the outline, white; a 2 px cap in each end column on
    rows 2 and 3. The groove proper is 93 wide, from the slider's left + 5.
  - Ticks (`paint::tick`): six 2×2 marks at y 17 on five divisions of the
    groove: ⌊93k/5⌋ in, the last held to 92 (`tickAt`). The same mark is
    the edit-mode grip's.
  - The translucent colors are `palette.h` constants, the same on every
    palette; those at 50% are alpha 127, because Qt rounds a blend up where
    Photon's rounds down.
  - Checked against `plugin_cdplayer-sound.png` at width 127, volume 0, in
    its box: 5 of 3096 pixels differ after 5-6-5 rounding, the shadow over
    the groove (photon-look.md). The thumb's place is
    round(travel × volume); Photon's is ⌊93 × volume⌋, held to 92, a pixel
    off in places.
  - In a row (`soundRow`) it is 98 px wide inside its box, Photon's 100 over all, and at
    least marginX + speaker + 4 + 40 + marginX, which no icon size takes past 98. The speaker
    and the slider are each centred in the height; the icon is at most the height less 4.
- **Edit-mode bar** (going away): 20 px raised bar with a grip, the name,
  pop-out and remove buttons; the rest of the slot veiled with face at 60%.
- **Python shelf's group header**, the model for titlebars: 20 px, a toggle
  cell in a lighter tone with a − or + made of 6x2 bars, the label on a
  lighter face, an etched divider along the bottom (`photon.py`
  `group_header`).
