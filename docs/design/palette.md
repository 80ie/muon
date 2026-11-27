# Palette

The palette is a ramp of twelve tones of one material, from near-black to
near-white with the face at tone 0, plus a few named colors that are not shades
of the face: ink, fill, selection, pager desk, and chrome, the window manager's
color. Painters ask for tones by number. The face color regenerates the ramp;
contrast and chroma scale it; any tone can be set by hand and put back.

Generation proposes, the user edits. From an image, jian suggests up to six
quiet palettes, any of which the user can load into the editor and customize.
Presets are saved palettes; history keeps the last fifty saves.

jian themes only itself unless "Export on save" is checked. Exports write the
palette into other programs' formats (fvwm, qt6ct, qt5ct, KDE, GTK 3, GTK 4)
from plain templates, each target off until turned on.

Themes can optionally be exported to other programs

Color selector: its own window, decorated by the WM, not modal. One per well.

# Settings

|      |         |
| ---- | ------- |
| Name | Palette |
| Type | Palette |
| Icon |

Palette settings are scoped to each workspace.

```
Palette
  ├─ Generate
  ├─ Presets
  ├─ History
  └─ Exports
```
