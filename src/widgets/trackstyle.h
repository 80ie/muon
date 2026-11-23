#pragma once

#include <QProxyStyle>

// The Windows style's progress bar, with narrower chunks in a deeper frame.
class TrackStyle : public QProxyStyle {
public:
    TrackStyle();

    int pixelMetric(
        PixelMetric metric, const QStyleOption* option, const QWidget* widget) const override;
    void drawControl(ControlElement element, const QStyleOption* option, QPainter* painter,
        const QWidget* widget) const override;
};
