# Shelves

muon is a set of shelves, modelled on Photon's shelf. One program runs them all
and owns their configuration, their palette and their settings. FVWM integration
is first priority, but the goal is to make it window-manager agnostic.

## Workspaces

A workspace is one monitor, named by its output (`DP-1`). Shelves attach to its
edges and reserve their room, so maximized windows stay clear of them.

## Shelves

A shelf runs the full length of its edge. Shelves on the left and right run the
full height; shelves on the top and bottom fit between them.

Its thickness is dragged from its inner edge and snaps to standard increments,
so that shelves stay tidy. The snap is an option, on by default.

- Increment: 26 px. One tray icon on side shelves, one row of tasks on top and bottom.
- One shelf per edge; each remembers its width and its height.
- Shelves are added from the Workspace node and removed on their own page; the last one stays.
- An item that doesn't fit a shelf keeps its place, greyed.

Items are laid along the shelf in order, each at its natural length. Separators
share what is left. With no separator, what is left is plain face at the shelf's
end. When the items do not fit, they shrink toward their minimum; past that the
last ones are cut off, and the settings tree marks them.

Items touch, each in its own raised edge, with no rule between them by default.
The shelf's spacing is a setting: above 0, a rule sits between two items with
that space either side.

Light comes from the upper left, always.

## Open and closed

A shelf can be closed to a thin strip along its edge, which is then all the room
it reserves. With auto-show, a closed shelf slides open over the windows while
the pointer is on its strip, and closes again when it leaves.

- A click on the ridge opens or closes the shelf; it keeps its thickness.
- Auto-show: closes 250 ms after the pointer leaves, not while a menu or drag is on.
- `muon --toggle <edge>`: the same as the click, for a keybind.

## Collapsed mode

A shelf setting. The shelf narrows to the size of an icon, and each item shows
its icon form:

- tasks: one icon per window, stacked; hovering one shows its title and
  thumbnail beside the shelf;
- tray: its icons, stacked;
- clock: hours over minutes
- anything without an icon form becomes a drawer: its type's icon, which flies
  the whole item out beside the shelf on a click.

## Horizontal shelves

A plug-in says which shelves it fits. New Item offers only those that fit. For
now:

**Native horizontal layout mode:**

- clock
- sound
- separator
- tasks
- groups and drawers.

**Only inside drawers:**

- Media
- World View
- Tray

## Menu

The shelf's context menu: Settings…, Quit. An item adds its own entries above
them (items.md). Quit with unsaved changes asks first.

# Settings

| Name                          | Type     | Default | Note                                                                                                                                                                                                                                                                                                                                                                                               |
| ----------------------------- | -------- | ------- | -------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| Shelf is open                 | Checkbox | Yes     |                                                                                                                                                                                                                                                                                                                                                                                                    |
| Auto-Show                     | Checkbox | No      |                                                                                                                                                                                                                                                                                                                                                                                                    |
| Resize by Standard Increments | Checkbox | Yes     |                                                                                                                                                                                                                                                                                                                                                                                                    |
| Spacing                       | Spinbox  | 0px     |                                                                                                                                                                                                                                                                                                                                                                                                    |
| Placement                     | Special  | Right   | Shelf position (left/right/top/bottom) is set by clicking an edge of the graphic. The active edge is lit lit up, to indicate it is selected. QNX uses raster images to draw the different states:<br>Base: `icons/bin__shelf__cfg_shelf.wgtp__000.png`<br>Edges: `icons/bin__shelf__cfg_shelf.wgtp__00{1-8}.png`<br>This is almost certainly not how we need to do it in 2026. Interesting though. |

Width is set by dragging the shelf.
