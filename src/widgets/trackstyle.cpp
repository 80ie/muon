#include "widgets/trackstyle.h"

#include <QStyleOption>
#include <qdrawutil.h>

using namespace Qt::StringLiterals;

TrackStyle::TrackStyle()
    : QProxyStyle(u"Windows"_s)
{
}

int TrackStyle::pixelMetric(
    PixelMetric metric, const QStyleOption* option, const QWidget* widget) const
{
    // The Windows style draws a chunk 2 pixels narrower than this, leaving the gap.
    if (metric == PM_ProgressBarChunkWidth)
        return 7;
    return QProxyStyle::pixelMetric(metric, option, widget);
}

void TrackStyle::drawControl(ControlElement element, const QStyleOption* option, QPainter* painter,
    const QWidget* widget) const
{
    if (element == CE_ProgressBarGroove)
        qDrawWinPanel(
            painter, option->rect, option->palette, true, &option->palette.brush(QPalette::Window));
    else
        QProxyStyle::drawControl(element, option, painter, widget);
}
