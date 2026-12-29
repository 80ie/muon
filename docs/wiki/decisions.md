# Decisions

Options tried or weighed, and why they lost. Newest first within a topic.

## Structure

- **Edit mode** (an overlay on the shelf: drag bars, pop-out and remove
  buttons, a strip of widgets to add) gave way to the settings tree
  (2026-11-24), which also handles groups, nesting and new items. It was
  deleted on 2026-11-25, with the freeze of foreign slots it needed (a
  foreign window sits above anything Qt paints). An item's menu and its
  page do what the bars did: Pop out or Dock, Remove.
- **Dock left and right** on the shelf's menu was dropped (2026-11-25):
  the side is switched in the settings window only.
- **Group headers and collapsing** were removed in the rewrite in favor of
  edit mode, and come back as titlebars (2026-11-24).
- **A key of muon's own** to open and close a shelf (2026-12-28) lost to
  `muon --toggle <edge>`, which the desktop binds: a grab on X and
  KGlobalAccel on KDE would be two of everything, and could take a key that
  fvwm has. The command asks the running panel over its socket before it
  starts anything else, and took 35 ms in the dev build.
- **`Shelf is Open` and `Auto-Show`**, two boxes on the shelf's page as in Photon, shipped in
  0.5.0 and gave way to one, `Auto-Hide Shelf` (2026-12-28). It says how the shelf starts. What
  the menu's `Auto Hide`, the ridge and `--toggle` do lasts until muon quits, so `config.toml`
  no longer keeps whether a shelf is open, and `load()` hides or opens one only where its
  `autohide` has changed.
- **Meters** and **launcher rows** were dropped in the rewrite.
- **INI vs TOML** was open since the rewrite; TOML won once the config became
  a tree (2026-11-24).

## Look

- **FvwmPager as World View** (2026-11-25): it cannot draw the rims or title
  rows, needs a new process per size, and a window to embed. The default is
  drawn by muon from the root properties; the pager stays behind a setting.

- **Side shelves at full height**, the top and bottom ones between them, with
  no mitre, was built first and kept for a day. Seen on the desktop it lost to
  Photon's corner (2026-12-25): the bottom shelf runs the full width and the
  side shelf stands on it. That is the default of a setting since (`corners`).

- **Whose the corners are** is one setting for the workspace, shown on each
  shelf's page as `Owns Corners`. A flag on each shelf was not taken: two that
  meet could both have it, or neither.

- **Separating widgets**: tiles (raised on a -2 ground), grooves and bays
  (sunk 2 px from the edges) were compared side by side; bays won, then lost
  because a task row inside a bay was framed more strongly than the bay.
  Etched edges (a rule above and below each slot with a separator between)
  drew four dark lines in about 11 px, more ink than anything they parted.
  One rule, space alone, and a lower ground for read-only widgets were mocked
  up; one rule won. It grew from two rows to three.
- **Spare room** was floored in tone -1 under the tasks for a while, then
  plain face; it goes to separators now.
- **Tasks against the rule**: held off it, a strip at the bottom of the list
  floated; 4 px and no rule beside tasks were rendered and lost.
- **Cracks between task rows** drew more ink than the rule between widgets.
- **Focused task at +4** glared; +2.
- **Button gradient** +3 to -3 under text read worse than flat +1.
- **Etched task rows**, as Photon 6.2.1's task buttons, made the widget's
  sides busy.
- **Pager colorsets in grey tones** (desk -4 on -2) looked unlike World
  View's own drawing; they take its colors. Before that, a foreground at -6
  drew the darkest lines on the shelf around empty desks.

## Behavior

- **The clock's formats** went from a time and a date with sizes, to a list of
  Qt formats of which the first that fit was shown (each line a fallback, a
  line break written `\n`, a table of syntax under it), to Photon's three
  checkboxes, which could not leave out the time. Tiles won (2026-12-24): the
  field reads as the clock does and needs no syntax. Two clocks for a big time
  over a small date were drawn too: each is in its own box, with an edge between.
- **Media's source** and **sound's output** were drop-downs; both moved to
  the item's menu, being set once and seldom changed.
- **Media's picture-in-picture monitor** was dropped: too small at shelf
  width.
- **Media keeping a playing player** until it stopped (Python) gave way to
  the one that started last.
- **`wpctl`** for reading sinks gave way to `pactl` alone.
- **Volume through `FvwmCommand`** gave way to direct `pactl`.
- **Following frames** for window geometry, and **root
  `SubstructureNotify`**, both lost events to Qt's compression (x11.md).
- **A native XEmbed tray** stays rejected (`photon_tray.py`).
- **Restarting the tray** on a palette change cost every program its icon;
  `--parent-bg` and a background pixel replaced it.
- **`KillClient`** on the old tray killed an icon's program; now
  `WM_DELETE_WINDOW`.
- **`EwmhBaseStruts`**, `--print-struts`, `--adjust-width` were dropped once
  fvwm3 was shown to honor struts.

## Icons

- **Per-image classification by a vision model** over all 1292 Photon
  pixmaps (2026-11-26) lost to the name-based rule in icons.md: it put 80
  icons in `misc`, split button state faces between `control` and `status`,
  and invented categories muon does not use (`people`, `time`). Its output
  cannot be audited file by file; `icons/phab/manifest.tsv` can.
- **Nesting the sorted tree by app and module** would be 287 directories.
  The lookup is by kind, and the filename already carries app and module.
- **Short icon names** (`stop.png`, `selected.png`) collide: widget name
  plus size gives 903 keys, 166 of them shared by 555 files across
  programs. The original `app__module__NNN.png` names stay.
