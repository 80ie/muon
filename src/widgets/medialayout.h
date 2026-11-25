#pragma once

#include <QRect>
#include <QSize>
#include <QString>

#include <array>
#include <chrono>

// The range the transport buttons' height is chosen from.
constexpr int smallestButton = 16;
constexpr int largestButton = 48;
// The range a line's size is chosen from, and its size unless chosen, in points.
constexpr int smallestText = 6;
constexpr int largestText = 48;
constexpr int defaultText = 10;

// Where each part of the media widget goes, top to bottom.
struct MediaLayout {
    // Null for a line without a row.
    QRect title;
    QRect subtitle;
    // Null when there is nothing for the well to show.
    QRect art;
    std::array<QRect, 4> buttons;
    // Both null when the trackbar is hidden.
    QRect track;
    QRect times;
    int height = 0;
};

// The height of a row for a line of `points`: 16 pixels at defaultText, and in proportion.
int lineHeightAt(int points);
// The layout `width` wide, with rows for the title and the subtitle `lines` tall, 0 for a line
// without a row, a well in the proportions of `art` if it is not empty, and buttons
// `buttonHeight` tall.
MediaLayout mediaLayout(
    int width, std::array<int, 2> lines, QSize art, bool track, int buttonHeight);

// What a full trackbar's fill counts.
constexpr int trackRange = 1000;
// How far `position` is into a track `length` long, out of trackRange.
int trackFill(std::chrono::microseconds position, std::chrono::microseconds length);
// The position a press at `x` asks for, on a trackbar whose fill runs across `contents`.
std::chrono::microseconds trackPosition(
    const QRect& contents, int x, std::chrono::microseconds length);
// m:ss under an hour, h:mm:ss from an hour on.
QString trackTime(std::chrono::microseconds time);
// How long playing at `rate` takes to carry `position` over its next whole second.
std::chrono::milliseconds untilNextSecond(std::chrono::microseconds position, double rate);

// A line too wide for its rect scrolls by a pixel a step and comes round again after a gap.
// `span` is the width of the line and the gap, 0 for a line that fits and stands still.
int marqueeStep(int offset, int span);
