# Palette

The palette is a ramp of twelve tones of one material, from near-black to
near-white with the face at tone 0, plus a few named colors that are not shades
of the face: ink, fill, selection, pager desk, and chrome, the window manager's
color. Painters ask for tones by number. The face color regenerates the ramp;
contrast and chroma scale it; any tone can be set by hand and put back.

Generation proposes, the user edits. From an image, muon suggests up to six
quiet palettes, any of which the user can load into the editor and customize.
Presets are saved palettes; history keeps the last fifty saves.

muon themes only itself unless "Export on save" is checked. Exports write the
palette into other programs' formats (fvwm, qt6ct, qt5ct, KDE, GTK 3, GTK 4)
from plain templates, each target off until turned on.

Themes can optionally be exported to other programs

Color selector: its own window, decorated by the WM, not modal. One per well.

# Settings

See [[settings/palette.md]]

## Generation

Colors correspond to, or complement, the lightness and hue of the face color.

- Borders: highlights and shadows should complement the face color and
  saturation level. White on a colorful face can look ugly.

All text should remain legible against its background. Specifically:

- ensure proper contrast for the following pairs: ink on face, field, active and
  balloon; dim ink on face; selection ink on selection; chrome's title text on
  chrome.
- Legible: at least WCAG 4.5:1 (PROVISIONAL: revisit). A text color that falls
  short moves toward the nearer end of the ramp until it passes.
- Glyph and outline: at least 3:1 on face.
- Accents (active, balloon, window) take hues from the image, Photon's lightness offsets from the face.
- Greys (sunk, outline, glyph, field, lattice, desk, current desk) follow the face: its hue, Photon's lightness offsets.
- Dim ink: at least 3:1 on face.
- Title: the active titlebar's text, white by default, at least 4.5:1 on chrome.
- Text already at black or white, or derived (dim ink, selection ink), moves its background or amount instead.
 