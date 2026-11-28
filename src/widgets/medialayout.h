#pragma once

#include <QRect>
#include <QSize>
#include <QString>

#include <array>
#include <chrono>

// The ranges, in percent, the transport buttons' width and height are chosen from.
constexpr int leastButtonWidth = 25;
constexpr int mostButtonWidth = 100;
constexpr int leastButtonHeight = 50;
constexpr int mostButtonHeight = 150;

enum class MediaAlignment { Left, Center, Right };
// The first glyph's ink lands 3 px in; the etch and outline take 2 px on the right.
constexpr int displayTextInset = 2;
constexpr int displayFillRight = 2;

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
// shown `fieldHeight` tall, a well in the proportions of `art` if it is not empty, and buttons that
// together are `widthShare` percent of the fields' width, each `heightShare` percent as tall as it
// is wide.
MediaLayout mediaLayout(int width, std::array<bool, 2> fields, QSize art, bool track,
    int widthShare, int heightShare, int fieldHeight);

// How wide a display field is in an item `width` wide.
int displayWidth(int width);
// Where text `advance` wide starts in a display field that holds it.
int displayTextX(const QRect& field, int advance, MediaAlignment alignment);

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
