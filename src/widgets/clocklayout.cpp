#include "widgets/clocklayout.h"

#include <algorithm>

namespace {

bool fits(const QFontMetrics& metrics, const QStringList& lines, int width)
{
    return std::ranges::all_of(
        lines, [&](const QString& line) { return metrics.horizontalAdvance(line) <= width; });
}

} // namespace

ClockLayout clockLayout(
    int width, const QFontMetrics& metrics, const QStringList& texts, int lineHeight)
{
    for (const QString& text : texts) {
        const QStringList lines = text.split(u'\n');
        if (!fits(metrics, lines, width))
            continue;
        const int step = metrics.lineSpacing();
        ClockLayout layout { { }, lineHeight + int(lines.size() - 1) * step };
        int baseline = (lineHeight + metrics.capHeight()) / 2;
        for (const QString& line : lines) {
            layout.lines.push_back(
                { line, QPoint((width - metrics.horizontalAdvance(line)) / 2, baseline) });
            baseline += step;
        }
        return layout;
    }
    return { { }, lineHeight };
}
