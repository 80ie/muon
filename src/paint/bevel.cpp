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

// One channel of row `row` of `rows` in Photon's gradient: both ends are scaled by 255/256, a step
// is their difference over `rows` rounded down, and the last row is the end.
int gradientChannel(int from, int to, int row, int rows)
{
    from = from * 255 >> 8;
    to = to * 255 >> 8;
    if (row == rows - 1)
        return to;
    return from + (((to - from) * 65536 / rows * row) >> 16);
}

QColor gradientRow(const QColor& top, const QColor& bottom, int row, int rows)
{
    return { gradientChannel(top.red(), bottom.red(), row, rows),
        gradientChannel(top.green(), bottom.green(), row, rows),
        gradientChannel(top.blue(), bottom.blue(), row, rows) };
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

void gradient(QPainter& p, const QRect& r, const QColor& top, const QColor& bottom)
{
    for (int row = 0; row < r.height(); ++row)
        p.fillRect(
            r.left(), r.top() + row, r.width(), 1, gradientRow(top, bottom, row, r.height()));
}

void groove(QPainter& p, const QRect& r, const Palette& palette)
{
    const int x = r.left() + 1;
    const int width = r.width() - 2;
    int y = r.top();
    for (const QColor& color : grooveShades)
        p.fillRect(x, y++, width, 1, color);
    p.fillRect(x, y++, width, 1, palette.outline);
    p.fillRect(x, y, width, 1, grooveLight);
    p.fillRect(r.left(), r.top() + 2, 1, 2, grooveShades[1]);
    p.fillRect(r.right(), r.top() + 2, 1, 2, grooveShades[1]);
}

void thumb(QPainter& p, const QRect& r, const Palette& palette)
{
    const QRect body = r.adjusted(0, 0, -1, -1);
    const QRect inner = body.adjusted(1, 1, -1, -1);
    const QRect face = inner.adjusted(1, 1, -1, -1);
    const QColor base = shade(palette.face, thumbLift);
    const QColor lit = shade(base, palette.button);
    const QColor shaded = shade(base, -palette.button);
    p.fillRect(r.left() + 1, r.bottom(), r.width() - 1, 1, thumbShadow);
    p.fillRect(r.right(), r.top() + 1, 1, r.height() - 2, thumbShadow);
    p.setPen(palette.outline);
    p.drawRect(body.adjusted(0, 0, -1, -1));
    p.setPen(shaded);
    farEdges(p, inner);
    p.setPen(lit);
    nearEdges(p, inner);
    gradient(p, face, lit, shaded);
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
    QLinearGradient ramp(0, inner.top(), 0, inner.bottom());
    ramp.setColorAt(0, top);
    ramp.setColorAt(1, bottom);
    p.fillRect(inner, ramp);
    p.setPen(palette.tone(-6));
    p.drawRect(r.adjusted(0, 0, -1, -1));
    bevel(p, inner, lit, shaded);
}

void etchedBox(QPainter& p, const QRect& r, const Palette& palette)
{
    etch(p, r);
    p.setPen(palette.outline);
    p.drawRect(r.adjusted(1, 1, -2, -2));
}

void textField(QPainter& p, const QRect& r, const Palette& palette)
{
    etchedBox(p, r, palette);
    const QRect inside = r.adjusted(2, 2, -2, -2);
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
    gradient(p, inside.adjusted(1, 1, -1, -1), top, bottom);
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

void divider(QPainter& p, const QRect& r, const Palette& palette, Qt::Orientation orientation)
{
    const QColor dark = shade(palette.face, -palette.button);
    const QColor light = shade(palette.face, palette.button);
    if (orientation == Qt::Horizontal) {
        p.fillRect(r.left(), r.top(), r.width(), 1, dark);
        p.fillRect(r.left(), r.top() + 1, r.width(), 1, light);
    } else {
        p.fillRect(r.left(), r.top(), 1, r.height(), dark);
        p.fillRect(r.left() + 1, r.top(), 1, r.height(), light);
    }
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

void separator(QPainter& p, const QRect& r, const Palette& palette, Qt::Edge side)
{
    const QColor dark = shade(palette.sunk, -palette.edge);
    p.save();
    p.setClipRect(r);
    p.fillRect(r, palette.sunk);
    const int column = side == Qt::LeftEdge ? r.right() : r.left();
    p.fillRect(column, r.top() + 1, 1, r.height() - 2, dark);
    p.fillRect(r.left(), r.bottom(), r.width(), 1, palette.outline);
    p.fillRect(r.left(), r.top() + 1, r.width(), 1, dark);
    p.fillRect(r.left(), r.top(), r.width(), 1, palette.outline);
    p.restore();
}

void pane(QPainter& p, const QRect& r, const Palette& palette)
{
    bevel(p, r, shade(palette.face, palette.button), shade(palette.face, -palette.button));
}

void strip(QPainter& p, const QRect& r, const Palette& palette)
{
    constexpr int gradientRows = stripHeight - 2;
    const QColor top = shade(palette.face, -palette.button);
    const QColor bottom = shade(palette.face, palette.button);
    for (int row = 0; row < gradientRows; ++row)
        p.fillRect(r.left() + 1, r.top() + row, r.width() - 2, 1,
            gradientRow(top, bottom, row, gradientRows));
    p.fillRect(r.left(), r.top() + gradientRows, r.width(), 1, stripDark);
    p.fillRect(r.left(), r.top() + gradientRows + 1, r.width(), 1, stripLight);
}

void well(QPainter& p, const QRect& r, const Palette& palette)
{
    p.fillRect(r, palette.sunk);
    p.setPen(shade(palette.sunk, -palette.button));
    nearEdges(p, r);
}

void tick(QPainter& p, QPoint at)
{
    p.fillRect(at.x(), at.y(), 1, 1, tickLight);
    p.fillRect(at.x() + 1, at.y(), 1, 1, tickMiddle);
    p.fillRect(at.x(), at.y() + 1, 1, 1, tickMiddle);
    p.fillRect(at.x() + 1, at.y() + 1, 1, 1, tickDark);
}

} // namespace paint
