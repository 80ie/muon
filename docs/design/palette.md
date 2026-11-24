# Palette

Draft, distilled from the old spec.

Every color jian draws comes from one file, and traces to one line in it.

The palette is a ramp of twelve tones of one material, from near-black to
near-white with the face at tone 0, plus a few named colors that are not
shades of the face: ink, fill, selection, pager desk, and chrome, the window
manager's color. Painters ask for tones by number. The face color regenerates
the ramp; contrast and chroma scale it; any tone can be set by hand and put
back.

Generation proposes, the user edits. From an image, jian suggests up to six
quiet palettes, each a candidate to load into the editor and push further.
Presets are saved palettes; history keeps the last fifty saves.

jian themes only itself unless asked. Exports write the palette into other
programs' formats (fvwm, qt6ct, qt5ct, KDE, GTK 3, GTK 4) from plain
templates, each target off until turned on.
