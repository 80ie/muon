#pragma once

#include <QFont>
#include <QFontMetrics>
#include <QString>

namespace paint {

// Photon's TextFont08, 8 pt at 96 dpi. In pixels, so that a scale doubles it exactly.
constexpr int textPixels = 11;

// Registers PrimaSans BT and PrimaSansMono BT, which come with the program.
void addFonts();
// The shelf's text and its fixed-pitch text at textPixels, unsmoothed and fully hinted as
// Photon draws them.
QFont textFont();
QFont fixedFont();

// `text` as it is, or cut to `width` and ended with three ASCII dots, as Photon's labels.
QString elided(const QString& text, const QFontMetrics& metrics, int width);

inline QFont atPoints(QFont font, int points)
{
    font.setPointSize(points);
    return font;
}

inline QFont semibold(QFont base)
{
    base.setWeight(QFont::DemiBold);
    return base;
}

} // namespace paint
