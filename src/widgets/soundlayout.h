#pragma once

#include <QRect>
#include <QSize>

// The volume slider's thumb, and the handle that holds it with its shadow.
constexpr QSize thumbSize(10, 17);
constexpr QSize handleSize(11, 18);
// Photon's speaker images, which scale with the icon's height.
constexpr QSize speakerSize(14, 16);
// A mark stands at each end of these divisions of the groove.
constexpr int tickDivisions = 5;

// Where each part of the sound widget goes.
struct SoundLayout {
    // Where the speaker goes. An output's own icon is centred in it.
    QRect speaker;
    // The room of the handle, from its place at 0 to its place at 1.
    QRect slider;
    // Five rows, the end caps included.
    QRect groove;
    int height = 0;
};

// The layout `width` wide, with icons `iconSize` tall.
SoundLayout soundLayout(int width, int iconSize);

// The layout of `size` on a shelf along the top or bottom: each part centred in the height, the
// icon no taller than it has room for.
SoundLayout soundRow(QSize size, int iconSize);
// The natural width of a row `height` tall, and the width at which the slider is shortest.
int soundRowWidth(int height, int iconSize);
int soundRowMinimumWidth(int height, int iconSize);

// The thumb's left edge on `slider` at `volume`, which runs from 0 to 1.
int thumbLeft(const QRect& slider, double volume);
// The volume a press at `x` on `slider` asks for.
double volumeAt(const QRect& slider, int x);
// The top left of the mark at `division`, from 0 to `tickDivisions`.
QPoint tickAt(const SoundLayout& layout, int division);
