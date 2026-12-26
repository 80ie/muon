#pragma once

#include <QRect>
#include <QtAssert>

// Whether a shelf at `side` of the screen lies along the top or the bottom, and holds a row.
constexpr bool isHorizontal(Qt::Edge side) { return side == Qt::TopEdge || side == Qt::BottomEdge; }

constexpr Qt::Orientation orientation(Qt::Edge side)
{
    return isHorizontal(side) ? Qt::Horizontal : Qt::Vertical;
}

// `r` with x and y exchanged, and width and height. A row is laid out and drawn as a column,
// transposed.
constexpr QRect transposed(const QRect& r) { return { r.y(), r.x(), r.height(), r.width() }; }

constexpr Qt::Edge opposite(Qt::Edge edge)
{
    switch (edge) {
    case Qt::TopEdge:
        return Qt::BottomEdge;
    case Qt::BottomEdge:
        return Qt::TopEdge;
    case Qt::LeftEdge:
        return Qt::RightEdge;
    case Qt::RightEdge:
        return Qt::LeftEdge;
    }
    Q_UNREACHABLE_RETURN(edge);
}

// The part of `r` along its `edge`, `thickness` thick.
constexpr QRect strip(const QRect& r, Qt::Edge edge, int thickness)
{
    switch (edge) {
    case Qt::TopEdge:
        return { r.x(), r.y(), r.width(), thickness };
    case Qt::BottomEdge:
        return { r.x(), r.y() + r.height() - thickness, r.width(), thickness };
    case Qt::LeftEdge:
        return { r.x(), r.y(), thickness, r.height() };
    case Qt::RightEdge:
        return { r.x() + r.width() - thickness, r.y(), thickness, r.height() };
    }
    Q_UNREACHABLE_RETURN(r);
}

// `r` without that strip.
constexpr QRect beside(const QRect& r, Qt::Edge edge, int thickness)
{
    return strip(r, opposite(edge), (isHorizontal(edge) ? r.height() : r.width()) - thickness);
}
