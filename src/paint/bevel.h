#pragma once

#include <QColor>
#include <QPoint>
#include <QRect>
#include <QString>

class QPainter;
struct Palette;

namespace paint {

constexpr int frameWidth = 6;
// The box's rows and columns around the widget it holds.
constexpr int boxEdge = 1;
constexpr int ruleHeight = 3;
// A title strip's rows: 17 of gradient and two lines under it.
constexpr int stripHeight = 19;

// Each painter takes the rect it occupies, its bevel included, and is lit from the upper left.
void raised(QPainter& p, const QRect& r, const Palette& palette);
// The last row and the right column are a light lip outside the outline.
void sunken(QPainter& p, const QRect& r, const Palette& palette, const QColor& floor);
void trough(QPainter& p, const QRect& r, const Palette& palette);
void bar(QPainter& p, const QRect& r, const QColor& color);
// Photon's gradient from `top` to `bottom`, a color to each row of `r`.
void gradient(QPainter& p, const QRect& r, const QColor& top, const QColor& bottom);
// Photon's slider groove, five rows tall: three shades, the outline and a light edge, with a 2 px
// cap in the first and last column.
void groove(QPainter& p, const QRect& r, const Palette& palette);
// Photon's slider thumb and its shadow: `r` is 1 px wider and taller than the thumb, which is
// its upper left. An outline, a bevel and a face that runs from light to dark.
void thumb(QPainter& p, const QRect& r, const Palette& palette);
// Photon's text field, outside in: an etch, the outline, a bevel on the top and left only, and the
// field's fill.
void textField(QPainter& p, const QRect& r, const Palette& palette);
// An etch round an outline, with nothing inside.
void etchedBox(QPainter& p, const QRect& r, const Palette& palette);
// Photon's color well: an etch, the outline, and `color` less a button's step on its top and left.
void swatch(QPainter& p, const QRect& r, const Palette& palette, const QColor& color);
// Photon's tab with `text`, `r` tall above its pane, its right edge a slant. Selected, it runs on
// over the pane's outline and bevel under it, to join the pane.
void tab(QPainter& p, const QRect& r, const Palette& palette, const QString& text, bool selected);
// Photon's push button, outside in: an etch, the outline, a bevel and a face that runs from light
// to dark. Down, both turn over.
void etchedButton(QPainter& p, const QRect& r, const Palette& palette, bool down);
// A 1 px box in the face's light and dark, with dark top-right and bottom-left corners.
void box(QPainter& p, const QRect& r, const Palette& palette);
// The same on `base`, which is lit and shaded by the palette's edge.
void box(QPainter& p, const QRect& r, const Palette& palette, const QColor& base);
// Photon's rim round a sunk part: 1 px, the face less a button's step on top and left and more
// on bottom and right, the corners light.
void rim(QPainter& p, const QRect& r, const Palette& palette);
// Photon's pane: a flat bevel, the face plus a button's step on top and left and less on the
// bottom and right.
void pane(QPainter& p, const QRect& r, const Palette& palette);
// A pane's title, `stripHeight` rows in Photon's font: a gradient from the face less a button's step to the face
// plus it over the width inside the bevel, then a dark line and a light one over the whole `r`.
void strip(QPainter& p, const QRect& r, const Palette& palette);
// Photon's well: the sunk base, dark on its top and left by a button's step.
void well(QPainter& p, const QRect& r, const Palette& palette);
// The inner edge of a panel, Photon's ridge: `frameWidth` columns, or for a horizontal shelf that
// many rows, a box between two outlines.
void frame(QPainter& p, const QRect& r, const Palette& palette, Qt::Orientation shelf);
// Turns the ridge of a side shelf at `side` into that of the shelf at `end`, the top or bottom:
// `r` is the last `frameWidth` rows of the ridge, already drawn, at that end.
void mitre(QPainter& p, const QRect& r, const Palette& palette, Qt::Edge side, Qt::Edge end);
// Photon's task button: an outer ring sunk and an inner one raised, on a flat face. Focused, the
// inner ring is an ink outline and a dark top and left, on the active color.
void taskButton(QPainter& p, const QRect& r, const Palette& palette, bool focused);
// The 4x4 triangle that marks a minimized task, in the lower right of the button `r`.
void minimizedMark(QPainter& p, const QRect& r, const Palette& palette);
// Photon's etched divider along `r`'s first two rows, or its first two columns if vertical: the
// face less a button's step, then plus it.
void divider(QPainter& p, const QRect& r, const Palette& palette, Qt::Orientation orientation);
// `ruleHeight` rows, or that many columns if vertical: dark toward the upper left.
void rule(QPainter& p, const QRect& r, const Palette& palette, Qt::Orientation orientation);
// Photon's empty room: an outline above and below, a dark row and column inside, the sunk base
// elsewhere. The column is on the inner side of a shelf at `side`, where Photon's is always on the
// left. At the top or bottom it is all transposed. A rect too short for that keeps its top rows,
// or its left columns.
void separator(QPainter& p, const QRect& r, const Palette& palette, Qt::Edge side);
// One 2x2 mark of a scale.
void tick(QPainter& p, QPoint at);

} // namespace paint
