# Clock

## Format

- Lines of text and tiles; a tile is a part of the time, shown as its value now
- \+ inserts a tile; a typed strftime code becomes one
- Each line has its own font: Font Style & Size follows the cursor's line
- Default: one line, `%a-%d %I:%M%p`
- Too wide: wraps at a space, then cut short

## Behavior

**horizontal shelf:** lines side by side.

**collapsed:**

> ```
> HH
> MM
> ```
