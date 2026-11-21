#include "paint/bevel.h"
#include "palette/palette.h"

#include <QLinearGradient>
#include <QPainter>

#include <algorithm>
#include <cmath>
#include <utility>

namespace {

// Photon shades by moving every channel the same amount, not by mixing in white or black.
QColor shifted(const QColor& color, int delta)
{
    const auto channel = [delta](int value) { return std::clamp(value + delta, 0, 255); };
    return QColor(channel(color.red()), channel(color.green()), channel(color.blue()));
}

// The top row of `r` and its column on the side the light comes from.
void nearEdges(QPainter& p, const QRect& r, Qt::Edge light)
{
    const int x = light == Qt::LeftEdge ? r.left() : r.right();
    p.drawLine(r.left(), r.top(), r.right(), r.top());
    p.drawLine(x, r.top(), x, r.bottom());
}

// The bottom row of `r` and its column on the side away from the light.
void farEdges(QPainter& p, const QRect& r, Qt::Edge light)
{
    const int x = light == Qt::LeftEdge ? r.right() : r.left();
    p.drawLine(r.left(), r.bottom(), r.right(), r.bottom());
    p.drawLine(x, r.top(), x, r.bottom());
}

void bevel(QPainter& p, const QRect& r, const QColor& lit, const QColor& shaded, Qt::Edge light)
{
    p.setPen(lit);
    nearEdges(p, r, light);
    p.setPen(shaded);
    farEdges(p, r, light);
}

} // namespace

namespace paint {

void raised(QPainter& p, const QRect& r, const Palette& palette, Qt::Edge light)
{
    bevel(p, r, palette.tone(3), palette.tone(-4), light);
}

void sunken(
    QPainter& p, const QRect& r, const Palette& palette, const QColor& floor, Qt::Edge light)
{
    const bool fromLeft = light == Qt::LeftEdge;
    const QRect outline = fromLeft ? r.adjusted(0, 0, -2, -2) : r.adjusted(1, 0, -1, -2);
    const QRect inside = outline.adjusted(1, 1, 0, 0);
    p.fillRect(inside, floor);
    p.setPen(palette.tone(-4));
    p.drawRect(outline);
    p.setPen(palette.tone(-2));
    nearEdges(p, inside, light);
    p.setPen(palette.tone(1));
    farEdges(p, fromLeft ? r.adjusted(1, 1, 0, 0) : r.adjusted(0, 1, -1, 0), light);
}

void trough(QPainter& p, const QRect& r, const Palette& palette, Qt::Edge light)
{
    const QRect outline = r.adjusted(0, 0, -1, -1);
    p.fillRect(outline.adjusted(1, 1, 0, 0), palette.tone(-2));
    p.setPen(palette.tone(-6));
    p.drawRect(outline);
    p.setPen(palette.tone(-4));
    nearEdges(p,
        light == Qt::LeftEdge ? outline.adjusted(1, 1, -1, -1) : outline.adjusted(2, 1, 0, -1),
        light);
}

void bar(QPainter& p, const QRect& r, const QColor& color, Qt::Edge light)
{
    if (r.isEmpty())
        return;
    p.fillRect(r, color);
    bevel(p, r, shifted(color, 40), shifted(color, -40), light);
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

void button(QPainter& p, const QRect& r, const Palette& palette, bool down, Qt::Edge light)
{
    QColor lit = palette.tone(3);
    QColor shaded = palette.tone(-3);
    if (down)
        std::swap(lit, shaded);
    const QRect inner = r.adjusted(1, 1, -1, -1);
    QLinearGradient gradient(0, inner.top(), 0, inner.bottom());
    gradient.setColorAt(0, lit);
    gradient.setColorAt(1, shaded);
    p.fillRect(inner, gradient);
    p.setPen(palette.tone(-6));
    p.drawRect(r.adjusted(0, 0, -1, -1));
    bevel(p, inner, lit, shaded, light);
}

void thumb(QPainter& p, const QRect& r, const Palette& palette)
{
    QLinearGradient gradient(0, r.top() + 1, 0, r.bottom() - 1);
    gradient.setColorAt(0, palette.tone(4));
    gradient.setColorAt(1, palette.tone(-1));
    p.fillRect(r.adjusted(1, 1, -1, -1), gradient);
    p.setPen(palette.tone(-6));
    p.drawRect(r.adjusted(0, 0, -1, -1));
}

void frame(QPainter& p, const QRect& r, const Palette& palette, Qt::Edge side)
{
    const int step = side == Qt::RightEdge ? 1 : -1;
    int x = side == Qt::RightEdge ? r.left() : r.right();
    for (int tone : { -6, 3, 0, 0, -3, -6, 3 }) {
        p.setPen(palette.tone(tone));
        p.drawLine(x, r.top(), x, r.bottom());
        x += step;
    }
}

void etched(QPainter& p, const QRect& r, const Palette& palette, Qt::Edge light)
{
    const bool fromLeft = light == Qt::LeftEdge;
    const QRect dark = fromLeft ? r.adjusted(0, 0, -2, -2) : r.adjusted(1, 0, -1, -2);
    p.setPen(palette.tone(3));
    p.drawRect(dark.translated(fromLeft ? 1 : -1, 1));
    p.drawPoint(fromLeft ? r.bottomLeft() : r.bottomRight());
    p.drawPoint(fromLeft ? r.topRight() : r.topLeft());
    p.setPen(palette.tone(-4));
    p.drawRect(dark);
}

void divider(QPainter& p, const QRect& r, const Palette& palette)
{
    p.setPen(palette.tone(-4));
    p.drawLine(r.left(), r.top(), r.right(), r.top());
    p.setPen(palette.tone(3));
    p.drawLine(r.left(), r.top() + 1, r.right(), r.top() + 1);
}

std::vector<int> separatorTones(SeparatorStyle style, int height)
{
    std::vector<int> tones(height, 0);
    if (style == SeparatorStyle::Flat || height == 0)
        return tones;
    const bool ridge = style == SeparatorStyle::Ridge;
    const int from = ridge ? 1 : -2;
    const int to = ridge ? -1 : 0;
    const int between = height - 2;
    for (int k = 1; k <= between; ++k)
        tones[k] = between == 1
            ? (from + to) / 2
            : int(std::lround(from + double(to - from) * (k - 1) / (between - 1)));
    tones.front() = ridge ? 2 : -3;
    if (height > 1)
        tones.back() = ridge ? -3 : 2;
    return tones;
}

void separator(QPainter& p, const QRect& r, const Palette& palette, SeparatorStyle style)
{
    int y = r.top();
    for (int tone : separatorTones(style, r.height())) {
        p.setPen(palette.tone(tone));
        p.drawLine(r.left(), y, r.right(), y);
        ++y;
    }
}

void tick(QPainter& p, QPoint at, const Palette& palette, Qt::Edge light)
{
    const bool fromLeft = light == Qt::LeftEdge;
    p.fillRect(at.x(), at.y(), 1, 2, palette.tone(fromLeft ? -3 : -5));
    p.fillRect(at.x() + 1, at.y(), 1, 2, palette.tone(fromLeft ? -5 : -3));
}

} // namespace paint
