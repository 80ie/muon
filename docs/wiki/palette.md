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

Which tone an edge uses belongs to the painter, not the palette; only the
button face's tones are the user's.

## Derived colors

- Dim ink: mixed in OKLab from the ink toward the face by an amount 0 to 1.
- Selection ink: whichever of the ink and the ramp's two ends is farthest
  from the selection in lightness.
- Chrome ramp, for exports: four tones `chrome-2` to `chrome+1`, the chrome's
  hue, lightness and chroma moved by the amounts that separated `chrome_bg`,
  `chrome_bg_lift` and `chrome_glow` from `color1` in the stock scheme.

## From image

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
   the most unlike the face of the rest, pager desk the most common of the
   rest, ink the darkest, brought to L 0.2 and chroma at most 0.03. Not grey
   while a non-grey exists. Selection kept 0.25 darker than the face; chrome
   L 0.3 to 0.42; fill and pager desk moved 0.15 from the face's L.
5. Spread named colors over candidates: a color's score is divided by one
   more than the colors of its hue (within 30°, or both under chroma 0.04)
   already taken by that candidate or given the same role by earlier ones.
   Without it every candidate took the same red and orange (issue #6).

On 2560x1440 wallpapers: decode 12 to 67 ms, clustering 4 to 13 ms, choice
under 1 ms, so it runs on the GUI thread.

`jian --import-scheme` maps a wallust scheme as `roles.j2` did: face color7,
ink color0 with each channel scaled by 0.1, fill color10, selection color4,
pager desk color14, chrome color1. `tang-beige.json` imports as the stock
palette exactly.

## Exports

A target is `exports/<name>/target.ini` (`destination`, `command`, `enabled`
under `[target]`) and `template`. Placeholders: `{tone-6}` to `{tone+5}`,
`{face}`, `{ink}`, `{dim}`, `{fill}`, `{selection}`, `{selection_ink}`,
`{pager_desk}`, `{chrome}`, `{chrome-2}` to `{chrome+1}`, with `:rgb` and
`:noHash` suffixes. Any other brace stops the export before anything is
written; there is no escape.

Shipped targets are copied from resources when `exports/` is missing, all
disabled. The previous file goes to `history/<target>/` first, unless it
already holds what would be written.

- fvwm: `~/.fvwm/colorsets`, then `FvwmCommand 'Read colorsets'`. Keeps the
  `FVWM_PHOTON_*` variables menus and modules read; drops colorsets 16 to 19.
- qt6ct, qt5ct: `~/.config/qt6ct/colors/jian.conf`, likewise qt5ct; point
  them at it once.
- KDE: `~/.local/share/color-schemes/Jian.colors`. Not
  `plasma-apply-colorscheme` as its command: it refuses a scheme in use.
- GTK 3: `~/.themes/Redmond97 Deer/gtk-3.0/gtk.css`; GTK 4:
  `~/.config/gtk-4.0/gtk.css`.
- Roles without a color take the nearest: CPU meter fill is fill, tooltip
  +5, visited link pager desk; KDE negative, positive, neutral text are
  chrome, fill, ink.
- Xresources deferred: no sixteen terminal colors without wallust.
