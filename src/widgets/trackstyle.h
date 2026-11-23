#pragma once

#include <QProxyStyle>

// The Windows style's progress bar, with narrower chunks.
class TrackStyle : public QProxyStyle {
public:
    TrackStyle();

    int pixelMetric(
        PixelMetric metric, const QStyleOption* option, const QWidget* widget) const override;
};
