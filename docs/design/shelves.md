# Shelves

jian is a set of shelves, modelled on Photon's shelf. One program runs them all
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

**Open**: the increment.

Items are laid along the shelf in order, each at its natural length. Separators
share what is left. With no separator, what is left is plain face at the shelf's
end. When the items do not fit, they shrink toward their minimum; past that the
last ones are cut off, and the settings tree marks them.

Between two items the shelf draws a rule, with space either side. The space is a
setting of the shelf.

Light comes from above, always. A shelf on the left or right is also lit from
the desktop's side: a shelf on the left from the upper right. Top and bottom
shelves are lit from the upper left. A top shelf lit from the desktop, below it,
would turn every raised thing sunk.

## Open and closed

A shelf can be closed to a thin strip along its edge, which is then all the room
it reserves. With auto-show, a closed shelf slides open over the windows while
the pointer is on its strip, and closes again when it leaves.

## Collapsed mode

A shelf setting. The shelf narrows to the size of an icon, and each item shows
its icon form:

- tasks: one icon per window, stacked; hovering one shows its title and
  thumbnail beside the shelf;
- tray: its icons, stacked;
- clock: hours over minutes, from a format of its own;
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
