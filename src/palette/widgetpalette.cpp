#include "palette/widgetpalette.h"

namespace {

// The selected row's bar lies this far under the desk's color.
constexpr int barShade = 44;
// Disabled text lies this far over the outline.
constexpr int disabledShade = 50;

} // namespace

QPalette widgetPalette(const Palette& palette)
{
    const QColor bright = palette.tone(lightestTone);
    QPalette result(palette.ink, palette.face, shade(palette.face, palette.bevel),
        shade(palette.face, -palette.bevel), shade(palette.face, -palette.button), palette.ink,
        bright, palette.field, palette.face);
    result.setColor(QPalette::Midlight, shade(palette.face, palette.button));
    result.setColor(QPalette::Shadow, palette.outline);
    result.setColor(QPalette::AlternateBase, shade(palette.face, palette.button));
    result.setColor(QPalette::Highlight, shade(palette.desk, -barShade));
    result.setColor(QPalette::HighlightedText, bright);
    result.setColor(QPalette::ToolTipBase, palette.balloon);
    result.setColor(QPalette::ToolTipText, palette.ink);
    const QColor disabled = shade(palette.outline, disabledShade);
    for (const QPalette::ColorRole role :
        { QPalette::WindowText, QPalette::Text, QPalette::ButtonText })
        result.setColor(QPalette::Disabled, role, disabled);
    return result;
}
