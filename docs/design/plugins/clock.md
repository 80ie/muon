# Clock

An ordered list of formats: Qt's date and time tokens, plus `\n` for a new
line. The clock shows the first whose lines all fit, centred, or nothing. A +
beside the list inserts a token. Photon's chain by default: `ddd-dd hh:mmAP`,
`hh:mm AP`, `HH:mm`.

Time and date each have a font (settings.md): by default Fixed, the time
semibold. Sizes are in points. Where the two do not fit side by side they shrink
together, keeping their proportion, down to 8 points, and are then cut short.

On a horizontal shelf the time and the date sit side by side. Collapsed, the
clock shows hours over minutes from a format of its own, and flies out whole on
a click.
