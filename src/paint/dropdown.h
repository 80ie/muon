#pragma once

#include <QRect>
#include <QString>

class QPainter;
struct Palette;

namespace paint {

// A raised button showing `text`, with the triangle that opens its menu.
void dropDown(QPainter& p, const QRect& r, const Palette& palette, Qt::Edge light,
    const QString& text, bool enabled);

} // namespace paint
