# Order of work

Each step is its own commits, the tree green after each. Steps marked done
go once the next is under way.

## Photon as the default theme

The target is `docs/wiki/photon-look.md`. jian's additions stay on, except
Media's trackbar; each gets a setting that gives back Photon's look.

1. Done: **One light.** Light from the upper left on every shelf; the light
   parameter leaves the painters and widgets.
2. Done: **Palette as bases.** Named base colors with Photon's defaults (face,
   sunk, outline, ink, field, active task, balloon, glyph, pager colors),
   each part's light and dark derived as base ±n per sRGB channel, n a
   palette setting (edge 50, button 20). The OKLCH ramp stays only behind
   exports until they move to the bases; the generator proposes bases.
3. Done: **Scale and fonts.** A whole-number scale for the shelf (2 on 1440p),
   fonts drawn at the scaled size. PrimaSans BT regular, bold and mono at
   8 pt, unsmoothed and fully hinted, shipped with jian.
4. Done: **Chrome.** The 6 px ridge, no inset, no rule and no spacing by default;
   every slot a raised 1 px box, its base ±50, so items abut on a seam.
5. Done: **Separator.** The sunk `c0` panel takes the spare room; tasks stop
   taking it.
6. Done: **Tasks** as Photon's buttons: two rings, focused cream with a black
   inner ring, the minimized triangle, native icons, three-dot elision.
   Pinned tiles, thumbnails and minimized-last restyled to match.
7. Done: **Clock.** One line, centred, an ordered list of formats where
   the first that fits wins; Photon's chain by default.
8. Done: **World View** drawn by jian from the window list, Photon's grid and
   window rectangles; FvwmPager kept behind a setting.
9. Done: **Media** as the CD Player: display field, mono font, stepped
   scrolling, four fixed bitmap buttons. Trackbar off by default; cover stays.
10. Done: **Sound** as Volume: Photon's speaker pair, thumb with its shadow,
    translucent groove with end caps, six ticks.

## Then, from the design docs

11. Done: **Sound's icon size, clock's insert menu.** Sound's icon size
    (16 to 48) in its settings; a + beside the clock's formats inserts a
    token.
12. Done: The plug-in interface and SDK, every built-in behind it, nothing changed
    on screen. In three steps, each green:
    1. Done: each item keeps its settings through a store the program gives it
       (same keys, same file); `Config` keeps only the shelf's own.
    2. Done: the item interface, a services struct (window list,
       PulseAudio, MPRIS) and the catalog as a registry of plug-in factories with
       their metadata, still linked in.
    3. Done: a shared SDK library with headers and a CMake package; the
       built-ins become modules found by `QPluginLoader` in the plug-in
       directories.
13. Done: The config as TOML, keyed by item, importing `config.ini` once.
14. Done: The settings tree in place of the Layout page and edit mode: header
    strip, New Item, Cancel and Done. In five steps, each green:
    1. Done: The page list becomes the tree as drawn: All Shelves, Workspace,
       Shelf with its items, then Palette with its pages. The shelf's page
       is the Layout page; nothing else changes.
    2. Done: The header strip on every item's page: name (kept in the config,
       carried by its window's title), type, icon and description, Window.
       A plain plug as the icon of every type that has none.
    3. Done: The tree edits the shelf: dragging moves an item, Before and After
       add a New Item, whose page lists the types that fit; Remove on every
       item's page. Unavailable items greyed, cut-off ones marked. The
       Layout page's list goes.
    4. Done: Cancel and Done in place of Revert and Save, for the config and the
       palette; closing the window or quitting with changes asks.
    5. Done: Edit mode goes. An item's menu: Settings…, Pop out or Dock, Remove,
       then its own entries; the shelf's: Settings…, Quit.
15. Done: The Font group in clock, media and tasks.
16. Done: **Settings as Photon's.** Each page is held against
    `docs/design/qnx-reference.md` and its screenshots in
    `docs/design/imgs/`, before and after. Photon's icons are copied from
    `icons/` into jian's resources. In steps, each green:
    1. Done: The window: Photon's font and face, "Desktop" and "Selected
       Component" title strips, `Add Plug-In:` with Before and After at their
       own width, Cancel, Apply and Done in a well across the bottom. Apply
       writes the config and palette and keeps the window open; Cancel puts
       back what changed since the last Apply.
    2. Done: The tree: filled triangles, each node's icon, one column; a warning
       triangle on an item cut off the end of the shelf.
    3. Done: The header strip on every node of the shelves: `Name:` at a fixed
       width, `Type:`, the type's large icon and description, the white
       divider; under it a black divider, or the page's groups under
       gradient section titles in two columns. Window leaves the page; the
       item's menu keeps Pop out. Remove and the page's groups sit above a
       rule at the bottom.
    4. Done: The Font group as Photon's: labels with colons, a narrow Size, a
       sample box. One font per item, so media's title and subtitle share
       one again.
    5. Done: Clock as Photon's: Show Date, Show Seconds, AM/PM format. Short of
       room it drops the date, then seconds, then AM/PM. Formats, the token
       menu and the syntax table go.
    6. Done: The shelf's page: Placement, Photon's 91 px square drawn by jian with
       its edges lit by the shelf's side (top and bottom unavailable until
       horizontal shelves); Options with `Spacing:`. Width goes.
    7. Done: Separator: header and black divider only; its shadow on the shelf's
       inner side.
    8. Done: New Item as Photon's: `New Type:` beside a list of types, Browse…
       under the label.
    9. Done: The Workspace page: the workspace's font, PrimaSans BT, Roman,
       Plain, 8 pt. Every control of an item's Font group starts on Default,
       the workspace's part; media leaves PrimaSansMono BT.
17. **Palette settings as Photon's.** In steps, each green:
    1. Done: Palette under Workspace, its pages with the header; icons and
       descriptions are the owner's to supply.
    2. Done: Photon's colour selector in place of QColorDialog: Red, Green, Blue,
       well and dropper; Palettes (picker.pal, copied as-is) and Patches (RGB,
       HLS) tabs; Cancel and Ok. Colour wells as on Photon's Taskbar page.
    3. Done: From Image, Presets, History and Exports as section and footer pages.
    4. Done: The Palette page: Face (ramp, Contrast, Chroma) and Shades (Edge,
       Button, Bevel, Dim) over wells in Shelf, Text and Desktop. The button
       tones, derived swatches and the ramp's Reset button went.
    5. Done: Generate in place of From Image, the name the spec uses (tree node
       and page title).
    6. Done: the icons from `icons/settings/` (`big/` for headers, `tree/` for
       the tree) and the owner's descriptions. Still to come from the owner:
       Generate's tree icon, Exports' large icon, History's description.
       `/icons` is git-ignored: an icon jian uses is added with `git add -f`
       and listed in `qt_add_resources` in `CMakeLists.txt`.
    7. Done: Generate as a horizontal split, Image over Candidates, every bar
       the page's width; Revert and Save As… in its footer.
18. Done: **Open GitHub issues** #18 to #22.
19. Done: **Generation as the spec says** (`docs/design/palette.md`,
    Generation): a `title` base; the greys follow the face; active, balloon
    and window take the image's hues; every text pair legible. Generation
    leaves edge alone, as no generated face clips at 50 (`docs/wiki/palette.md`).
    Decided with the owner on 2026-11-29, still for the owner to paste into
    `docs/design/palette.md`, Generation:

    ```
    - Greys (sunk, outline, glyph, field, lattice, desk, current desk) follow the face: its hue, Photon's lightness offsets.
    - Accents (active, balloon, window) take hues from the image, Photon's lightness offsets from the face.
    - Dim ink: at least 3:1 on face.
    - Title: the active titlebar's text, white by default, at least 4.5:1 on chrome.
    - Text already at black or white, or derived (dim ink, selection ink), moves its background or amount instead.
    ```

20. Groups, titlebars (Photon's 19 px header), collapsing.
21. Drawers and flyouts.
22. Shelf sets with their monitor and palette, several shelves, horizontal
    shelves (Photon's taskbar rows).
23. Closing a shelf, auto-show, standard increments of a tray slot; the
    shelf page's three options.
24. Collapsed mode.
