#include "widgets/clocklayout.h"
#include "paint/font.h"

#include <QFontMetrics>
#include <QStringList>

#include <algorithm>

namespace {

// Photon's box of 23 less its two edges.
constexpr int lineBox = 21;

QStringList wrapped(const QString& line, const QFontMetrics& metrics, int width)
{
    if (metrics.horizontalAdvance(line) <= width)
        return { line };
    QStringList rows { QString() };
    for (const QString& word : line.split(u' ', Qt::SkipEmptyParts)) {
        const QString longer = rows.back().isEmpty() ? word : rows.back() + u' ' + word;
        if (rows.back().isEmpty() || metrics.horizontalAdvance(longer) <= width)
            rows.back() = longer;
        else
            rows.append(word);
    }
    for (QString& row : rows)
        row = paint::elided(row, metrics, width);
    return rows;
}

} // namespace

ClockLayout clockLayout(int width, const std::vector<ClockText>& lines)
{
    ClockLayout layout;
    int rowsHeight = 0;
    for (const ClockText& line : lines) {
        const QFontMetrics metrics(line.font);
        for (const QString& row : wrapped(line.text, metrics, width)) {
            layout.rows.push_back({ row, line.font, { } });
            rowsHeight += metrics.height();
        }
    }
    const int spare = lineBox - QFontMetrics(paint::textFont()).height();
    layout.height = std::max(lineBox, rowsHeight + spare);
    int top = (layout.height - rowsHeight) / 2;
    for (ClockRow& row : layout.rows) {
        const QFontMetrics metrics(row.font);
        row.origin = QPoint((width - metrics.horizontalAdvance(row.text)) / 2,
            top + (metrics.height() + metrics.capHeight()) / 2);
        top += metrics.height();
    }
    return layout;
}
