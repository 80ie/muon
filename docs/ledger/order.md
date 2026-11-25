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
16. Groups, titlebars (Photon's 19 px header), collapsing.
17. Drawers and flyouts.
18. Shelf sets with their monitor and palette, several shelves, horizontal
    shelves (Photon's taskbar rows).
19. Closing a shelf, auto-show, standard increments of a tray slot.
20. Collapsed mode.
