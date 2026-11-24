# MPRIS

## Choosing a player

Automatic: of the players playing, the one that started last; with none
playing, the one that started last; else the first the bus lists. The Python
widget kept a playing player until it stopped instead.

Pinned, the choice is the well-known name less any `.instance…` suffix
(`vlc` for `org.mpris.MediaPlayer2.vlc.instance4242`): a unique bus name
lasts one run, and the suffix of a player that can run twice carries its pid.

## Position

MPRIS does not signal position. The trackbar advances on a local timer
between `Seeked` signals and state changes, only while playing and visible,
and fires when the time shown next turns over a second at the player's rate.
Position is read again when the state, rate or track changes, since each can
move it without `Seeked`. A drag seeks on release with `SetPosition` and the
track id, or `Seek` by the distance for a player that gives no id. Some
players send the track id as a string, not an object path. Hidden when
`CanSeek` is false or there is no length.

## Cover art

`mpris:artUrl` is whatever a web page put there. A fetch is abandoned past
8 MB, ten seconds, or a track change; at most three redirects, http or https
only. A local cover must be a regular file under 8 MB, read directly.
Private addresses are not refused: the result is only decoded as an image,
and the browser could fetch the URL anyway.

## Formats

`%field%` for `title` (the file name if none), `artist`, `album`,
`albumartist`, `track`, `disc`, `year` (of `xesam:contentCreated`),
`genre`, `composer`, `length`, `filename`; lists joined with commas. A
missing field gives nothing; an unknown `%word%` or lone `%` stays as
written. `<b>` `</b>` `<i>` `</i>` toggle to the end of the line if left
open; other `<…>` is text. Values are never parsed for markup. An empty
format takes no row; one that gives nothing keeps its row, so height does
not follow metadata. With no track the title is "—".
