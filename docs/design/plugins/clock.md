# Clock

Draft.

> A clock shows the time and the date in formats of your own.

The time at the start, the date at the end, each from a format: Qt's date and
time tokens, with a new line where the format has one, `<b>` and `<i>` for
spans. A [+] beside each format inserts a token, each shown with what it
gives now (`dddd   Tuesday`), or Bold or Italic. This replaces the sheet of
tokens.

Time and date each have a font (settings.md): by default Fixed, the time
semibold. Sizes are in points. Where the two do not fit side by side they
shrink together, keeping their proportion, down to 8 points, and are then cut
short.

On a horizontal shelf the time and the date sit side by side. Collapsed, the
clock shows hours over minutes from a format of its own, and flies out whole
on a click.
