# Media

## Description

Top to bottom: a display field for the title, a second for the subtitle when its
format gives text, the cover, transport buttons, and, if turned on, a trackbar
and the times.

Side shelves only, for now. A Winamp-style face could reuse the same players
through the MPRIS service.

## Title & Subtitle

Title and subtitle are formats of the track's fields (`%title%`, `%artist%`,
`%album%`, …) with `<b>` and `<i>`. If a field's text is too long, it scrolls
one character to the left every half second. The fields and album cover show
whichever source last started playing, or one chosen in the item's menu.

Title and subtitle share the same font.

## Buttons

Rewind, Stop, Play, Fast-forward.

## Settings

**Display Options**

| Name          | Type      | Default          | Note                     |
| ------------- | --------- | ---------------- | ------------------------ |
| Player        | Combo box | Auto             |                          |
| Title         | Line edit | `<b>%title%</b>` |                          |
| Subtitle      | Line edit | `%artist%`       |                          |
| Button height | Spinbox   | 75%              | Of a button's width      |
| Button width  | Spinbox   | 75%              | Of the text area's width |
| Trackbar      | Checkbox  | False            |                          |
| Alignment     | Combo box | Left             | Title and subtitle       |

**Font Style & Size** (Default.)
