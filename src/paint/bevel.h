#pragma once

#include <QColor>
#include <QPoint>
#include <QRect>

#include <vector>

class QPainter;
struct Palette;

namespace paint {

constexpr int frameWidth = 7;
constexpr int dividerHeight = 2;

enum class SeparatorStyle { Flat, Channel, Ridge };

// Each painter takes the rect it occupies, its bevel included. One whose sides differ takes
// `light`, the side the light comes from: Qt::LeftEdge or Qt::RightEdge.
void raised(QPainter& p, const QRect& r, const Palette& palette, Qt::Edge light);
// The last row and the column away from the light are a light lip outside the outline.
void sunken(
    QPainter& p, const QRect& r, const Palette& palette, const QColor& floor, Qt::Edge light);
void trough(QPainter& p, const QRect& r, const Palette& palette, Qt::Edge light);
void bar(QPainter& p, const QRect& r, const QColor& color, Qt::Edge light);
// Five rows tall.
void groove(QPainter& p, const QRect& r, const Palette& palette);
void button(QPainter& p, const QRect& r, const Palette& palette, bool down, Qt::Edge light);
void thumb(QPainter& p, const QRect& r, const Palette& palette);
// The inner edge of a panel docked to `side`: two nested bevels around a face channel.
void frame(QPainter& p, const QRect& r, const Palette& palette, Qt::Edge side);
// A dark outline over a light one a pixel down and away from the light, as Photon's task buttons.
void etched(QPainter& p, const QRect& r, const Palette& palette, Qt::Edge light);
// `dividerHeight` rows tall.
void divider(QPainter& p, const QRect& r, const Palette& palette);
// The tone of each row of a separator `height` rows tall, top first.
std::vector<int> separatorTones(SeparatorStyle style, int height);
// As tall as `r`, one row of `separatorTones` to each of its rows.
void separator(QPainter& p, const QRect& r, const Palette& palette, SeparatorStyle style);
// One 2x2 mark of a scale.
void tick(QPainter& p, QPoint at, const Palette& palette, Qt::Edge light);

} // namespace paint
