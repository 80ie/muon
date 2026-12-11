#pragma once

#include <QRect>
#include <QString>

class QFont;
class QPainter;
struct Palette;

namespace paint {

constexpr int titlebarHeight = 19;

// Photon's group header in `r`, `titlebarHeight` tall: a raised box, a toggle cell with a − or,
// `collapsed`, a +, and `name` in `font`, cut to fit.
void titlebar(QPainter& p, const QRect& r, const Palette& palette, const QString& name,
    const QFont& font, bool collapsed);

} // namespace paint
