# Clock

Formatted with Qt's date and time tokens, plus:

- newline: `\n`
- `<b>` and `<i>` for spans. A [+] beside each format inserts a token.

Time and date each have a font (settings.md): by default Fixed, the time
semibold. Sizes are in points. Where the two do not fit side by side they shrink
together, keeping their proportion, down to 8 points, and are then cut short.

On a horizontal shelf the time and the date sit side by side. Collapsed, the
clock shows hours over minutes from a format of its own, and flies out whole on
a click.
