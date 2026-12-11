#include "paint/titlebar.h"
#include "paint/bevel.h"
#include "paint/font.h"
#include "palette/palette.h"

#include <QPainter>

namespace {

constexpr QSize cell(15, 17);
constexpr int glyphSize = 6;
constexpr int armWidth = 2;
constexpr int nameIndent = 19;
constexpr int nameBaseline = 13;

} // namespace

namespace paint {

void titlebar(QPainter& p, const QRect& r, const Palette& palette, const QString& name,
    const QFont& font, bool collapsed)
{
    box(p, r, palette);
    const QRect toggle(r.topLeft() + QPoint(1, 1), cell);
    p.fillRect(toggle, shade(palette.face, -palette.button));
    const QPoint glyph = toggle.topLeft() + QPoint(4, 7);
    p.fillRect(QRect(glyph, QSize(glyphSize, armWidth)), palette.glyph);
    if (collapsed)
        p.fillRect(QRect(glyph + QPoint(2, -2), QSize(armWidth, glyphSize)), palette.glyph);
    p.setFont(font);
    p.setPen(palette.ink);
    const int room = r.width() - nameIndent - 2;
    p.drawText(
        r.left() + nameIndent, r.top() + nameBaseline, elided(name, QFontMetrics(font), room));
}

} // namespace paint
