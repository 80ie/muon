#include "widgets/trackstyle.h"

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
