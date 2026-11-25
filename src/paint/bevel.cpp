#include "paint/bevel.h"
#include "palette/palette.h"

#include <QLinearGradient>
#include <QPainter>

#include <utility>

namespace {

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

// Photon's etch: black on top and left, white on bottom and right, the other two corners left
// alone.
void etch(QPainter& p, const QRect& r)
{
    p.fillRect(r.left(), r.top(), r.width() - 1, 1, etchDark);
    p.fillRect(r.left(), r.top() + 1, 1, r.height() - 2, etchDark);
    p.fillRect(r.left() + 1, r.bottom(), r.width() - 1, 1, etchLight);
    p.fillRect(r.right(), r.top() + 1, 1, r.height() - 2, etchLight);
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
    bevel(p, r, shade(color, 40), shade(color, -40));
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

void textField(QPainter& p, const QRect& r, const Palette& palette)
{
    etch(p, r);
    const QRect outline = r.adjusted(1, 1, -1, -1);
    const QRect inside = outline.adjusted(1, 1, -1, -1);
    p.setPen(palette.outline);
    p.drawRect(outline.adjusted(0, 0, -1, -1));
    p.fillRect(inside, palette.field);
    p.setPen(shade(palette.field, -palette.edge));
    nearEdges(p, inside);
}

void etchedButton(QPainter& p, const QRect& r, const Palette& palette, bool down)
{
    etch(p, r);
    const QRect outline = r.adjusted(1, 1, -1, -1);
    const QRect inside = outline.adjusted(1, 1, -1, -1);
    QColor lit = shade(palette.face, palette.bevel);
    QColor shaded = shade(palette.face, -palette.bevel);
    QColor top = shade(palette.face, palette.button);
    QColor bottom = shade(palette.face, -palette.button);
    if (down) {
        std::swap(lit, shaded);
        std::swap(top, bottom);
    }
    const QRect face = inside.adjusted(1, 1, -1, -1);
    // The first and last rows, at their centres, are the end colors.
    QLinearGradient gradient(0, face.top() + 0.5, 0, face.bottom() + 0.5);
    gradient.setColorAt(0, top);
    gradient.setColorAt(1, bottom);
    p.fillRect(face, gradient);
    p.setPen(palette.outline);
    p.drawRect(outline.adjusted(0, 0, -1, -1));
    bevel(p, inside, lit, shaded);
}

void box(QPainter& p, const QRect& r, const Palette& palette) { box(p, r, palette, palette.face); }

void box(QPainter& p, const QRect& r, const Palette& palette, const QColor& base)
{
    bevel(p, r, shade(base, palette.edge), shade(base, -palette.edge));
}

void rim(QPainter& p, const QRect& r, const Palette& palette)
{
    bevel(p, r, shade(palette.face, -palette.button), shade(palette.face, palette.button));
}

void frame(QPainter& p, const QRect& r, const Palette& palette)
{
    const QColor lit = shade(palette.face, palette.edge);
    const QColor shaded = shade(palette.face, -palette.edge);
    int x = r.left();
    for (const QColor& color :
        { palette.outline, lit, palette.face, palette.face, shaded, palette.outline }) {
        p.setPen(color);
        p.drawLine(x, r.top(), x, r.bottom());
        ++x;
    }
}

void taskButton(QPainter& p, const QRect& r, const Palette& palette, bool focused)
{
    const QColor lit = shade(palette.face, palette.edge);
    const QColor shaded = shade(palette.face, -palette.edge);
    const QRect inner = r.adjusted(1, 1, -1, -1);
    const QRect fill = r.adjusted(2, 2, -2, -2);
    bevel(p, r, shaded, lit);
    if (focused) {
        p.setPen(palette.ink);
        p.drawRect(inner.adjusted(0, 0, -1, -1));
        p.fillRect(fill, palette.active);
        p.setPen(shade(palette.active, -palette.edge));
        nearEdges(p, fill);
    } else {
        p.fillRect(fill, palette.face);
        bevel(p, inner, lit, shaded);
    }
}

void minimizedMark(QPainter& p, const QRect& r, const Palette& palette)
{
    constexpr int size = 4;
    constexpr int inset = 4;
    const QColor color = shade(palette.glyph, -32);
    for (int row = 0; row < size; ++row)
        p.fillRect(r.right() - inset - row, r.bottom() - inset - size + 1 + row, row + 1, 1, color);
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

void separator(QPainter& p, const QRect& r, const Palette& palette)
{
    const QColor dark = shade(palette.sunk, -palette.edge);
    p.save();
    p.setClipRect(r);
    p.fillRect(r, palette.sunk);
    p.fillRect(r.left(), r.top() + 1, 1, r.height() - 2, dark);
    p.fillRect(r.left(), r.bottom(), r.width(), 1, palette.outline);
    p.fillRect(r.left(), r.top() + 1, r.width(), 1, dark);
    p.fillRect(r.left(), r.top(), r.width(), 1, palette.outline);
    p.restore();
}

void tick(QPainter& p, QPoint at, const Palette& palette)
{
    p.fillRect(at.x(), at.y(), 1, 2, palette.tone(-3));
    p.fillRect(at.x() + 1, at.y(), 1, 2, palette.tone(-5));
}

} // namespace paint
