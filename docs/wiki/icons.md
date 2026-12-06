# Icons

Photon's own icons, as files. Everything below was read from
`icons/phab_pixmaps/index.json` (1292 records), `git ls-files`,
`CMakeLists.txt` and the sort script's output, and counted programmatically.
The images themselves were not checked by eye, so a category is a claim
about a name, not about pixels.

## The set

1292 pixmaps from 63 Photon programs, in 287 resource collections
(`app__module`). Filenames are `app__module__NNN.png`: `app` is the
program path under `/usr/photon` (e.g. `photon__bin__voyager`), `module`
the PhAB resource (`button_db.wgtp`, `Icon.wgti`), `NNN` its order in the
collection. `index.json` gives per icon: widget name, `cls` (the Photon
class it belongs to), width, height, colour count, `rid`.

237 distinct sizes, from 4×7 to 1391×632; median 24×18, 115 icons at
24×20, 43 at 48×48. Colour counts: median 38, max 256. Largest programs:
appbuilder 217, pkg-installer 143, qnxinstall 143, voyager 119, phplay 57,
pfm 50, vpoker 50.

The shelf itself has 33: `Icon.wgti` (24×18 and 48×48, all plugins share
them), `db.wgtp` 15 (tree icons 18×17, `@but_*` 20×15, 6×2, 6×6),
`cfg_shelf.wgtp` 9 (the 91×91 edge picker and four 65×14 / 14×65 edge
marks), `new_*.wgt*` 7 (34×48, 41×46 for shelf and world).

## The tree

`icons/phab/<category>/`, flat, original filenames. `/icons/phab` is
gitignored, so the set is local.

## What muon compiles

The owner picks and names the icons; `qt_add_resources` in `CMakeLists.txt`
lists the ones in use. `icons/settings/tree/` holds the tree's icons (drawn
at 18×17), `icons/settings/big/` the page headers'. Each built-in names both
in its `src/widgets/<id>.json`; `registry_test` fails if one names none or a
file that is missing. `icons/speaker.png` and `speaker-muted.png` are the
sound item's own art.

A slot with no icon yet gets its own copy of the directory's
`placeholder.png`, named for the slot (`big/clock.png`, `tree/tray.png`),
so the owner replaces the file and rebuilds with no code change.

| category | n | what is in it |
| --- | --- | --- |
| deco | 169 | window chrome, dialog banners, splash and background bodies |
| action | 164 | new, open, save, cut, print, install, edit, tool buttons |
| file | 144 | folders, documents, packages, executable and symlink marks |
| game | 110 | card faces, gems, pegs, coins, level and pass buttons |
| type | 107 | PhAB widget-class marks (`iicon`, `imenu`), shelf item icons (`ico_plugin`) |
| app | 106 | program icons, `Icon.wgti` sizes, launcher entries |
| status | 95 | warning, lock, marked, progress, selection state faces |
| nav | 87 | arrows, up/down/left/right, page, sort, align, transfer |
| media | 86 | play, pause, eject, volume, channel, DVD control |
| net | 74 | repository, dialup, hotlist, mail, link marks |
| anim | 58 | animation frames, sparkle, rolling, progress frames |
| control | 27 | radio, toggle, slider, pane and button shells |
| symbol | 26 | calculator signs, print-corner marks |
| text | 20 | fonts, styles, alignment, text editing marks |
| device | 19 | monitor, screen, window and device marks |

`icons/phab/manifest.tsv` lists every file with its category, the rule that
assigned it, and the app, module, widget, `rid`, size and colour count. The
`rule` column is `collection` (a whole collection shares one category) or
`widget:<keyword>` (the widget name matched a keyword, `(...fix)` for an
override). 686 files came from widget names, 606 from collection defaults.

## The sort

`~/.cache/muon-icons/sort.py` (local, not in git). Three tiers, in order:

1. **Widget keyword.** The widget name is split at camelCase and
   underscores, state suffixes (`_arm`, `_set`, `_norm`, `_ghost`, `_dim`,
   `_s`) are dropped, and the tokens are matched against keyword lists per
   category, at token start. 364 files have widget names that carry no
   information: `PtLabel`, `PtButton`, `PtBkgd`, `PtMenuButton`, `?`, empty,
   and names starting with `@` (the tree button marks). All of them fall to
   tier 2.
2. **Collection default.** Each of the 287 collections is given one
   category by hand: `cards.wgtp` game, `image_db.wgtp` media,
   `Select.wgtw` action, `Icon.wgti` app, `launchmenu_db.wgtp` app,
   `taskbar_button.wgtp` control.
3. **Overrides** for keywords that read the wrong program: `stop` is a
   media control in phplay and a browser stop button in voyager, so
   `voyager/button_db` `stop` is control; `dial` inside appbuilder's
   `cbdialog` (a callback dialog) is type; `icon_*` in phplay's
   `tree_icons` is file; `next`/`prev` in phplay's window are media.

`deco` is the fallback for collections whose names say nothing.

Rejected options are in [decisions.md](decisions.md#icons).
