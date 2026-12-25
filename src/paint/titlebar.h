#pragma once

#include <QRect>
#include <QString>

class QFont;
class QPainter;
struct Palette;

namespace paint {

constexpr int titlebarHeight = 19;

// Photon's group header in `r`: a raised box, a toggle cell with a − or, `collapsed`, a +, and
// `name` in `font`, cut to fit. In a taller rect the box and cell fill it, the rest is centred.
void titlebar(QPainter& p, const QRect& r, const Palette& palette, const QString& name,
    const QFont& font, bool collapsed);

// The width of the titlebar that shows `name` whole, for one at the end of a row.
int titlebarLength(const QString& name, const QFont& font);

} // namespace paint
