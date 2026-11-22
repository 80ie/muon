#include "widgets/soundlayout.h"

#include <algorithm>

namespace {

constexpr int sideInset = 6;
constexpr int verticalInset = 4;
constexpr int fieldHeight = 19;
constexpr int gap = 3;
// The groove sits this far into the thumb's height, and starts this far from the left edge.
constexpr int grooveDrop = 6;
constexpr int grooveLeft = 28;
constexpr int shortestGroove = 20;
constexpr QRect speaker(0, 1, 17, 15);

} // namespace

SoundLayout soundLayout(int width)
{
    SoundLayout l;
    l.thumbTop = verticalInset;
    l.speaker = speaker.translated(sideInset, l.thumbTop);
    l.groove = QRect(grooveLeft, l.thumbTop + grooveDrop,
        std::max(shortestGroove, width - sideInset - grooveLeft), 5);
    l.output = QRect(
        sideInset, l.thumbTop + thumbSize.height() + gap, width - 2 * sideInset, fieldHeight);
    l.height = l.output.bottom() + 1 + verticalInset;
    return l;
}

int thumbLeft(const QRect& groove, double volume)
{
    return groove.left() + qRound((groove.width() - thumbSize.width()) * volume);
}

double volumeAt(const QRect& groove, int x)
{
    const int travel = std::max(1, groove.width() - thumbSize.width());
    return std::clamp(double(x - groove.left() - thumbSize.width() / 2) / travel, 0.0, 1.0);
}
