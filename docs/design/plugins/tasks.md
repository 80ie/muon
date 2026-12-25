# Look

---

### Chrome

Two rings on a flat face. The focused one is cream inside an ink ring, and a
minimized one has a small triangle in its lower right and carries a thumbnail of
the window as it was.

### Text

Long titles: truncated by three dots, full title shown whole in a tooltip on
hover.

### Icons

Fallback order:

> Native (provided) -> (Too small?) -> Theme icon

## Vertical Panel

A row per window on the current page.

### Pinned

Windows on every page (sticky) are tiles in a strip above the rows: icon only
while narrow, icon and title once wide.

### Thumbnails

As the list outgrows its room, thumbnails shrink to a floor, then turn into
plain rows, oldest first, then the list scrolls.

## Horizontal Panel

On a horizontal shelf tasks become a taskbar: a button per window sharing the
length, pinned tiles at one end. Collapsed, they are a column of icons; hovering
one shows its title and thumbnail beside the shelf.

- As many rows as fit, filled down each column.
- Pinned tiles at the left.
- Minimized windows keep their place.

# Settings

---

The titles have a font (settings.md). Tile size, thumbnail height and floor stay
settings.

## Display Options

| Option            | Type     | Default | Min  | Help text                                      |
| ----------------- | -------- | ------- | ---- | ---------------------------------------------- |
| Task height       | Spinbox  | 24px    | 22px | Height of open tasks (requires vertical panel) |
| Pinned height     | Spinbox  | 32px    | 22px | Height of pinned tiles                         |
| Thumbnail height  | Spinbox  | 136px   | ?    |                                                |
| Thumbnail minimum | Spinbox  | 80px    | ?    |                                                |
| Theme icons       | Checkbox | No      |      | Prefer theme icons?                            |

## Font Style & Size

Default.
