#include "paint/titlebar.h"
#include "paint/bevel.h"
#include "paint/font.h"
#include "palette/palette.h"

#include <QPainter>

namespace {

constexpr int cellWidth = 15;
constexpr int glyphSize = 6;
constexpr int armWidth = 2;
constexpr int nameIndent = 19;
constexpr int nameBaseline = 13;
constexpr int nameEnd = 2;

} // namespace

namespace paint {

void titlebar(QPainter& p, const QRect& r, const Palette& palette, const QString& name,
    const QFont& font, bool collapsed)
{
    box(p, r, palette);
    const QRect toggle(r.left() + 1, r.top() + 1, cellWidth, r.height() - 2);
    p.fillRect(toggle, shade(palette.face, -palette.button));
    const int lower = (r.height() - titlebarHeight) / 2;
    const QPoint glyph = toggle.topLeft() + QPoint(4, 7 + lower);
    p.fillRect(QRect(glyph, QSize(glyphSize, armWidth)), palette.glyph);
    if (collapsed)
        p.fillRect(QRect(glyph + QPoint(2, -2), QSize(armWidth, glyphSize)), palette.glyph);
    p.setFont(font);
    p.setPen(palette.ink);
    const int room = r.width() - nameIndent - nameEnd;
    p.drawText(r.left() + nameIndent, r.top() + nameBaseline + lower,
        elided(name, QFontMetrics(font), room));
}

int titlebarLength(const QString& name, const QFont& font)
{
    return nameIndent + QFontMetrics(font).horizontalAdvance(name) + nameEnd;
}

} // namespace paint
