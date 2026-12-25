#include "widgets/soundlayout.h"

#include <algorithm>

namespace {

constexpr int marginX = 3;
constexpr int marginY = 2;
// Between the speaker and the slider.
constexpr int iconGap = 4;
constexpr int shortestSlider = 40;
// Photon's 100 px, less the box's two edges.
constexpr int rowWidth = 98;
// The groove starts half a handle in, less the cap it has beyond its ends.
constexpr int grooveInset = handleSize.width() / 2 - 1;
// The groove's top row lies this far below the handle's top, and a mark this far above its bottom.
constexpr int grooveDrop = 6;
constexpr int tickRise = 2;

} // namespace

SoundLayout soundLayout(int width, int iconSize)
{
    SoundLayout l;
    const int speakerWidth = qRound(double(speakerSize.width()) * iconSize / speakerSize.height());
    l.speaker = QRect(marginX, marginY, speakerWidth, iconSize);
    const int sliderLeft = l.speaker.right() + 1 + iconGap;
    // Beside a taller icon the slider sits on its middle.
    const int sliderTop = marginY + std::max(0, (iconSize - handleSize.height()) / 2);
    l.slider = QRect(sliderLeft, sliderTop, std::max(shortestSlider, width - marginX - sliderLeft),
        handleSize.height());
    l.groove = QRect(l.slider.left() + grooveInset, l.slider.top() + grooveDrop,
        l.slider.width() - 2 * grooveInset, 5);
    l.height = marginY + std::max(iconSize, handleSize.height()) + marginY;
    return l;
}

SoundLayout soundRow(QSize size, int iconSize)
{
    const int icon = std::min(iconSize, size.height() - 2 * marginY);
    SoundLayout l = soundLayout(size.width(), icon);
    const int drop = (size.height() - handleSize.height()) / 2 - l.slider.top();
    l.slider.translate(0, drop);
    l.groove.translate(0, drop);
    l.speaker.moveTop((size.height() - icon) / 2);
    l.height = size.height();
    return l;
}

int soundRowMinimumWidth(int height, int iconSize)
{
    return soundRow(QSize(0, height), iconSize).slider.right() + 1 + marginX;
}

int soundRowWidth(int height, int iconSize)
{
    return std::max(rowWidth, soundRowMinimumWidth(height, iconSize));
}

int thumbLeft(const QRect& slider, double volume)
{
    return slider.left() + qRound((slider.width() - handleSize.width()) * volume);
}

double volumeAt(const QRect& slider, int x)
{
    const int travel = std::max(1, slider.width() - handleSize.width());
    return std::clamp(double(x - slider.left() - thumbSize.width() / 2) / travel, 0.0, 1.0);
}

QPoint tickAt(const SoundLayout& layout, int division)
{
    const int length = layout.groove.width() - 2;
    const int offset = division == 0 ? 0 : std::min(length - 1, length * division / tickDivisions);
    return { layout.groove.left() + 1 + offset, layout.slider.bottom() - tickRise };
}
