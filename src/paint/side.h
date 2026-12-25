#pragma once

#include <QRect>

// Whether a shelf at `side` of the screen lies along the top or the bottom, and holds a row.
constexpr bool isHorizontal(Qt::Edge side) { return side == Qt::TopEdge || side == Qt::BottomEdge; }

// `r` with x and y exchanged, and width and height. A row is laid out and drawn as a column,
// transposed.
constexpr QRect transposed(const QRect& r) { return { r.y(), r.x(), r.height(), r.width() }; }
