#pragma once

#include <QRect>
#include <QSize>
#include <QString>

#include <array>
#include <chrono>

// The range the transport buttons' height is chosen from.
constexpr int smallestButton = 16;
constexpr int largestButton = 48;

// Where each part of the media widget goes, top to bottom.
struct MediaLayout {
    // The display fields, null for one that is not shown.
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

// The layout `width` wide, with a display field for each of the title and the subtitle that is
// shown `fieldHeight` tall, a well in the proportions of `art` if it is not empty, and buttons
// `buttonHeight` tall.
MediaLayout mediaLayout(int width, std::array<bool, 2> fields, QSize art, bool track,
    int buttonHeight, int fieldHeight);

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

// A display scrolls by a character a step, round a text `span` characters long.
int marqueeStep(int offset, int span);
