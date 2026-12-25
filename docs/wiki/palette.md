# Palette in numbers

## Why a ramp

The old `roles.j2` named about forty colors, most of them the face lightened
or darkened by amounts measured off a reference image a pixel at a time.
Ranked by OKLab lightness the twenty-six face-derived roles fell into about
twelve clusters, some pairs indistinguishable. Hence twelve tones; renders
no longer match the Python shelf's goldens to the pixel.

Approximate lightness: -6 0.30, -5 0.40, -4 0.50, -3 0.57, -2 0.61,
-1 0.645, 0 0.676, +1 0.71, +2 0.77, +3 0.82, +4 0.876, +5 0.91. Steps are
fine near the face and coarse at the ends. Generated in OKLCH: hue held,
lightness stepped, chroma tapered toward the ends.

Which tone an edge uses belongs to the painter, not the palette.

## Bases

Photon's way (`photon-look.md`): each part has a base of its own, and its
light and dark are the base moved by n in every channel, clamped to 0..255.
`shade(base, n)` does it; negative n darkens. The defaults are Photon's:

- face `d8d8d8` (items, buttons, the shelf, the ramp's tone 0), sunk `c0c0c0`
  (separators, World View's pane), outline `4b4b4b`, ink `000000`, glyph
  `606060` (the header's + and −), field `f4f4f4`, active `f9f4e4` (the
  focused task's fill), balloon `feffb1`;
- World View: desk `c4c5b0`, current desk `e4e0da`, window `8c8cff` (the
  focused window's rim), lattice `ffffff`;
- chrome `5c8bdf`, Photon's active titlebar, and title `ffffff`, its text;
  selection and fill as before.

The greys follow the face: its hue and chroma at fixed OKLab lightness offsets, scaled by Contrast
and tapered as the ramp is (`greys` in `palette.h`, `Palette::followFace`). The offsets are
measured off Photon's defaults against its face `d8d8d8` (L 0.882): sunk −0.074, outline −0.469,
glyph −0.393, field +0.085, lattice +0.118, desk −0.065, current desk +0.026. At contrast 1 the
stock face gives Photon's sunk, outline, glyph, field and lattice exactly; desk and current desk
come out plain grey (`c3c3c3`, `e1e1e1`) where Photon's are slightly tinted. Generation and edits
of the face itself (choosing it, Contrast, Chroma) recompute them; choosing or resetting another
tone does not, and their own wells set them independently until the next such edit. Cancel on the
face selector puts back every grey. Covered by `PaletteTest::stockGreysAreFollowedExactly`,
`greysTakeTheFacesHueAndLieInOrder`, `ExtractTest::greysFollowTheFace` and
`PalettePageTest::faceEditsRecomputeTheGreys`, `otherTonesLeaveGreysAlone`,
`faceCancelRestoresHandSetGreys`.

Three amounts, whole numbers from 0 to 255: `edge` 50 is the ±n of every
item's box and the shelf's ridge; `button` 20 runs a button's gradient from
face+button to face−button; `bevel` 40 sets a button's bevel at face±bevel.

Nothing draws from the bases yet: every painter still asks the ramp, which
runs off the face, so the default panel is grey. Each part moves to its base
in the step that redraws it.

In `palette.ini` the keys are `sunk`, `outline`, `glyph`, `field`, `active`,
`balloon`, `desk`, `current_desk`, `window`, `lattice`, `title`, `edge`,
`button` and `bevel` under `[palette]`. A file without them loads with the defaults, as
every preset and history entry does. The desk was `pager_desk`: an older
file's value is the desk, and new files write `desk`. `button_top` and
`button_bottom`, the tones of a button's face before the face took `button`,
are ignored on load and no longer written. Covered by `palette_test`.

## Derived colors

- Dim ink: mixed in OKLab from the ink toward the face by an amount 0 to 1.
- Selection ink: whichever of the ink and the ramp's two ends is farthest
  from the selection in lightness.
- Chrome ramp, for exports: four tones `chrome-2` to `chrome+1`, the chrome's
  hue, lightness and chroma moved by the amounts that separated `chrome_bg`,
  `chrome_bg_lift` and `chrome_glow` from `color1` in the stock scheme.

## Generate

1. Downscale to 128 px on the long side by picking pixels, not averaging, so
   a small red seal stays red. Past 2560 px, decode at that size where the
   format allows (JPEG); others past Qt's 256 MB limit are refused.
2. k-means in OKLab, k = 16, k-means++ from a fixed seed. Merge clusters
   closer than 0.04 into the larger.
3. Clamp each color into a face: lightness 0.576 to 0.736 (so tone -6 stays
   above 0.2 and +5 below 0.97), chroma at most 0.05, hue kept. Faces closer
   than 0.03 in a and b and 0.1 in L make one candidate, which must cover 4%
   of the image. At most six, most common first. Displayed chroma eased to
   0.035·tanh(C/0.035).
4. Named colors from the image's other colors (at least 1%): selection most
   unlike the face (a/b distance plus its chroma), chrome the strongest, fill
   the most unlike the face of the rest, ink the darkest, brought to L 0.2
   and chroma at most 0.03. Not grey while a non-grey exists. Selection kept
   0.25 darker than the face; chrome L 0.3 to 0.42; fill moved 0.15 from the
   face's L. Active, balloon and window are picked after them like selection
   (most unlike the face, not grey while a non-grey exists): the picked
   color's hue and chroma, at the face's L plus Photon's offset and chroma at
   most Photon's, measured against its face `d8d8d8`: active +0.085 and 0.022,
   balloon +0.099 and 0.098, window −0.190 and 0.166.
5. Spread named colors over candidates: a color's score is divided by one
   more than the colors of its hue (within 30°, or both under chroma 0.04)
   already taken by that candidate or given the same role by earlier ones.
   Without it every candidate took the same red and orange (issue #6).
6. Legibility, after the greys follow the face: a text color that falls short
   of its ratio moves in OKLab lightness away from its background (toward 0 if
   darker, else toward 1), hue kept, in steps of 0.01 until it passes or
   reaches the end. Ink 4.5:1 on face, field, active and balloon; title 4.5:1
   on chrome; glyph and outline 3:1 on face. Dim ink (3:1 on face) is derived,
   so `dim` is lowered toward 0; selection ink (4.5:1 on selection) likewise,
   so the selection moves away from its ink. A title still short at white
   darkens the chrome: the stock `5c8bdf`, which a one-color image keeps, is
   3.4:1 under white. Contrast is WCAG 2's
   (`contrast` in `oklab.h`). Only generation does this; hand edits are never
   corrected.

Measured 2026-11-29 in Python, OKLab and WCAG formulas: Photon's disabled
text `7b7d7b` is 2.9:1 on its face and its white title on `5c8bdf` 3.4:1. No
generated face clips at edge 50: its channels stay within 85 to 202 (L 0.576
to 0.736, chroma at most 0.05), so generation leaves edge, button and bevel
at Photon's.

On 2560x1440 wallpapers: decode 12 to 67 ms, clustering 4 to 13 ms, choice
under 1 ms, so it runs on the GUI thread.

`muon --import-scheme` maps a wallust scheme as `roles.j2` did: face color7,
ink color0 with each channel scaled by 0.1, fill color10, selection color4,
desk color14, chrome color1. `tang-beige.json` imported as the stock palette
exactly until the stock became Photon's bases.

## Exports

A target is `exports/<name>/target.ini` (`destination`, `command`, `enabled`
under `[target]`) and `template`. Placeholders: `{tone-6}` to `{tone+5}`,
`{face}`, `{ink}`, `{dim}`, `{fill}`, `{selection}`, `{selection_ink}`,
`{chrome}`, `{chrome-2}` to `{chrome+1}`, and the bases `{sunk}`, `{outline}`,
`{glyph}`, `{field}`, `{active}`, `{balloon}`, `{desk}`, `{current_desk}`,
`{window}`, `{lattice}`, `{title}`, with `:rgb` and `:noHash` suffixes. `{pager_desk}`
is `{desk}` under its old name.

A base takes a shade of 1 to 255 either way: `{face+50}`, `{sunk-50:rgb}`.
Chrome, dim and selection ink take none; chrome keeps its four tones. A shade
is of the base, while `{face}` is the ramp's face with its chroma scaled, so
the two part when chroma is not 1. A brace before a letter that names no
color stops the export before anything is written; any other brace is text, so
a template can hold CSS rules if a space or a line's end follows their brace.

Shipped targets are copied from resources when `exports/` is missing, all
disabled. The previous file goes to `history/<target>/` first, unless it
already holds what would be written.

- fvwm: `~/.fvwm/colorsets`, then `FvwmCommand 'Read colorsets'`. Keeps the
  `FVWM_PHOTON_*` variables menus and modules read; drops colorsets 16 to 19.
- qt6ct, qt5ct: `~/.config/qt6ct/colors/muon.conf`, likewise qt5ct; point
  them at it once.
- KDE: `~/.local/share/color-schemes/Muon.colors`. Not
  `plasma-apply-colorscheme` as its command: it refuses a scheme in use.
- GTK 3: `~/.themes/Muon/gtk-3.0/gtk.css`, a whole theme in one file, named
  `Muon` in the desktop's settings once; GTK 4: `~/.config/gtk-4.0/gtk.css`,
  colors over libadwaita's own theme.
  The GTK 3 theme draws Photon's button (outline, bevel 40, gradient 20) and
  field in CSS, with no images, so all of it follows the palette. It keeps the
  stock `edge`, `button` and `bevel`: a template has no name for the amounts.
  Its arrows and check mark are the icon theme's symbolic icons. Checked
  2026-12-24 on a private `Xvfb`, GTK 3.24.52, with a window of common widgets
  and Thunar, on the stock palette and a tan one: no CSS errors.
- The fvwm, KDE and GTK 3 targets draw the active title's text in `{title}`.
- Roles without a color take the nearest: CPU meter fill is fill, tooltip
  +5, visited link desk; KDE negative, positive, neutral text are
  chrome, fill, ink.
- Xresources deferred: no sixteen terminal colors without wallust.

## Settings pages

Under Workspace, Palette has Generate, Presets, History and Exports as pages of their own.
Palette's header description is the owner's choice of Goethe's line from *Faust*, italic in two
verse lines, its attribution right-aligned; header descriptions are Qt rich text, with `p` given
no margins so three lines fit under the divider.
Generate is two sections, `Image` and `Candidates`: a sunken well (`paint::sunken`) holds the
thumbnail, the file's name is its tooltip, and a file that cannot be read puts a word or two in
the well instead (`Too large`, or Qt's own text) and empties the strip and the list. The page
takes a dropped file too. Presets, History and Exports are a list over `PageFooter`. Exports
shows `GTK 3`, `GTK 4` and `KDE` for `gtk3`, `gtk4` and `kde`, keeping the id in the item's data;
a target the page does not know shows as its id. Verified 2026-11-26 on a private `Xvfb` with
`muon --settings` and a copy of the config: an image opened through `Open…`, a text file for the
error, a candidate clicked, the tooltip, each footer.
On 2026-11-29 the owner had Generate's sections stacked, `Image` over `Candidates`, so every bar
spans the page: the image's colors a 32 px sunken bar under the well (`Open…` beside the well),
each candidate a 40 px bar drawn by a delegate across its row with 3 px round it for the
selection. Six rows (276 px) fit the list's 285 px at the window's natural size. The selected row
is the candidate equal to the edited palette, or none. The footer has `Revert` (back to the saved
palette, on only while unsaved) and `Save As…`, the Presets page's dialog. Verified on a private
`Xvfb` with Qt's own file dialog (`XDG_CURRENT_DESKTOP` empty; KDE's dialog failed there to start
its KIO workers): a pick enabled Revert, and Revert cleared the selection.

Palette is two rows of sections. `Face` holds the ramp's strip (a click on a tone opens the color
selector, a right click on one set by hand offers `Reset`), `Contrast:` and `Chroma:`; `Shades`
holds `Edge:`, `Button:`, `Bevel:` and `Dim:`, the last in percent. Under them a well for each
named color: `Shelf` has sunk, outline, glyph, active and fill, `Text` ink, field, selection and
balloon, `Desktop` desk, current desk, window, lattice, chrome and title. A well sits 9 px from its
section's edge and 28 px from the next (`settings-taskbar.png`). The strip asks 28 px a tone, which
makes the page 502 px wide, the widest page and so the window's width. Verified the same day: a
tone and the Sunk well each opened the selector, Escape closed it, and Edge typed to 80 showed 80.
Each well keeps one non-modal selector, an independent window with a title and border; a second
click on the well raises it. Verified in `fvwm-rig` on 2026-11-27: settings remained editable,
and Cancel, Escape and the window manager's Close restored the opening color. Its X properties
and the before-and-after check are in `fvwm.md`.
The ramp keeps one selector the same way: a click on any tone while it is open raises it. Its
Cancel puts back only the tone (face, chroma and the greys for tone 0), so edits made
elsewhere meanwhile stay (`PalettePageTest`). Not checked in `fvwm-rig`; it is the wells' window.
