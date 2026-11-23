#pragma once

#include <QRect>
#include <QSize>

#include <array>
#include <chrono>

// The range the transport buttons' height is chosen from.
constexpr int smallestButton = 16;
constexpr int largestButton = 48;

// Where each part of the media widget goes. The heights are the Python shelf's, which took them
// off the reference screenshot.
struct MediaLayout {
    // Null when there is nothing for the well to show.
    QRect art;
    QRect title;
    // Null when the trackbar is hidden.
    QRect track;
    std::array<QRect, 4> buttons;
    int height = 0;
};

// The layout `width` wide, with a well in the proportions of `art` if it is not empty, and
// buttons `buttonHeight` tall.
MediaLayout mediaLayout(int width, QSize art, bool track, int buttonHeight);

// What a full trackbar's fill counts.
constexpr int trackRange = 1000;
// How far `position` is into a track `length` long, out of trackRange.
int trackFill(std::chrono::microseconds position, std::chrono::microseconds length);
// The position a press at `x` asks for, on a trackbar whose fill runs across `contents`.
std::chrono::microseconds trackPosition(
    const QRect& contents, int x, std::chrono::microseconds length);
// How long playing at `rate` takes to move the fill by a pixel of `contents`.
std::chrono::milliseconds trackStep(
    const QRect& contents, std::chrono::microseconds length, double rate);

// A title too wide for its rect scrolls by a pixel a step and comes round again after a gap.
// `span` is the width of the title and the gap, 0 for a title that fits and stands still.
int marqueeStep(int offset, int span);
