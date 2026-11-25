#include "paint/bevel.h"
#include "palette/palette.h"

#include <QLinearGradient>
#include <QPainter>

#include <algorithm>
#include <utility>

namespace {

// Photon shades by moving every channel the same amount, not by mixing in white or black.
QColor shifted(const QColor& color, int delta)
{
    const auto channel = [delta](int value) { return std::clamp(value + delta, 0, 255); };
    return QColor(channel(color.red()), channel(color.green()), channel(color.blue()));
}

// The top row of `r` and its left column.
void nearEdges(QPainter& p, const QRect& r)
{
    p.drawLine(r.left(), r.top(), r.right(), r.top());
    p.drawLine(r.left(), r.top(), r.left(), r.bottom());
}

// The bottom row of `r` and its right column.
void farEdges(QPainter& p, const QRect& r)
{
    p.drawLine(r.left(), r.bottom(), r.right(), r.bottom());
    p.drawLine(r.right(), r.top(), r.right(), r.bottom());
}

void bevel(QPainter& p, const QRect& r, const QColor& lit, const QColor& shaded)
{
    p.setPen(lit);
    nearEdges(p, r);
    p.setPen(shaded);
    farEdges(p, r);
}

} // namespace

namespace paint {

void raised(QPainter& p, const QRect& r, const Palette& palette)
{
    bevel(p, r, palette.tone(3), palette.tone(-4));
}

void sunken(QPainter& p, const QRect& r, const Palette& palette, const QColor& floor)
{
    const QRect outline = r.adjusted(0, 0, -2, -2);
    const QRect inside = outline.adjusted(1, 1, 0, 0);
    p.fillRect(inside, floor);
    p.setPen(palette.tone(-4));
    p.drawRect(outline);
    p.setPen(palette.tone(-2));
    nearEdges(p, inside);
    p.setPen(palette.tone(1));
    farEdges(p, r.adjusted(1, 1, 0, 0));
}

void trough(QPainter& p, const QRect& r, const Palette& palette)
{
    const QRect outline = r.adjusted(0, 0, -1, -1);
    p.fillRect(outline.adjusted(1, 1, 0, 0), palette.tone(-2));
    p.setPen(palette.tone(-6));
    p.drawRect(outline);
    p.setPen(palette.tone(-4));
    nearEdges(p, outline.adjusted(1, 1, -1, -1));
}

void bar(QPainter& p, const QRect& r, const QColor& color)
{
    if (r.isEmpty())
        return;
    p.fillRect(r, color);
    bevel(p, r, shifted(color, 40), shifted(color, -40));
}

void groove(QPainter& p, const QRect& r, const Palette& palette)
{
    int y = r.top();
    for (int tone : { -1, -3, -4, -6, 3 }) {
        p.setPen(palette.tone(tone));
        p.drawLine(r.left(), y, r.right(), y);
        ++y;
    }
}

void button(QPainter& p, const QRect& r, const Palette& palette, bool down)
{
    QColor lit = palette.tone(3);
    QColor shaded = palette.tone(-3);
    QColor top = palette.tone(palette.buttonTop);
    QColor bottom = palette.tone(palette.buttonBottom);
    if (down) {
        std::swap(lit, shaded);
        std::swap(top, bottom);
    }
    const QRect inner = r.adjusted(1, 1, -1, -1);
    QLinearGradient gradient(0, inner.top(), 0, inner.bottom());
    gradient.setColorAt(0, top);
    gradient.setColorAt(1, bottom);
    p.fillRect(inner, gradient);
    p.setPen(palette.tone(-6));
    p.drawRect(r.adjusted(0, 0, -1, -1));
    bevel(p, inner, lit, shaded);
}

void frame(QPainter& p, const QRect& r, const Palette& palette)
{
    int x = r.left();
    for (int tone : { -6, 3, 0, 0, -3, -6, 3 }) {
        p.setPen(palette.tone(tone));
        p.drawLine(x, r.top(), x, r.bottom());
        ++x;
    }
}

void etched(QPainter& p, const QRect& r, const Palette& palette)
{
    const QRect dark = r.adjusted(0, 0, -2, -2);
    p.setPen(palette.tone(3));
    p.drawRect(dark.translated(1, 1));
    p.drawPoint(r.bottomLeft());
    p.drawPoint(r.topRight());
    p.setPen(palette.tone(-4));
    p.drawRect(dark);
}

void rule(QPainter& p, const QRect& r, const Palette& palette)
{
    p.setPen(palette.tone(-4));
    p.drawLine(r.left(), r.top(), r.right(), r.top());
    p.setPen(palette.tone(-3));
    p.drawLine(r.left(), r.top() + 1, r.right(), r.top() + 1);
    p.setPen(palette.tone(2));
    p.drawLine(r.left(), r.top() + 2, r.right(), r.top() + 2);
}

void tick(QPainter& p, QPoint at, const Palette& palette)
{
    p.fillRect(at.x(), at.y(), 1, 2, palette.tone(-3));
    p.fillRect(at.x() + 1, at.y(), 1, 2, palette.tone(-5));
}

} // namespace paint
