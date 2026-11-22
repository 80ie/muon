#include "paint/dropdown.h"
#include "paint/bevel.h"
#include "palette/palette.h"

#include <QPainter>

namespace {

constexpr int inset = 6;
constexpr int triangleWidth = 7;
constexpr int triangleHeight = 4;

} // namespace

void paint::dropDown(QPainter& p, const QRect& r, const Palette& palette, Qt::Edge light,
    const QString& text, bool enabled)
{
    button(p, r, palette, false, light);
    const QColor color = enabled ? palette.ink : palette.tone(-4);

    const int left = r.right() + 1 - inset - triangleWidth;
    const int top = r.top() + (r.height() - triangleHeight) / 2;
    for (int row = 0; row < triangleHeight; ++row)
        p.fillRect(left + row, top + row, triangleWidth - 2 * row, 1, color);

    QRect field = r.adjusted(inset, 1, 0, -1);
    field.setRight(left - inset - 1);
    p.setPen(color);
    p.drawText(field, Qt::AlignLeft | Qt::AlignVCenter,
        p.fontMetrics().elidedText(text, Qt::ElideRight, field.width()));
}
