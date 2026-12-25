#pragma once

#include "paint/side.h"

#include <QRect>

#include <span>
#include <vector>

struct ThicknessLimits {
    int least = 0;
    int most = 0;
};

// How thin and how thick the shelf on `edge` can be.
constexpr ThicknessLimits thicknessLimits(Qt::Edge edge)
{
    return isHorizontal(edge) ? ThicknessLimits { 32, 136 } : ThicknessLimits { 110, 420 };
}

// `thickness` as Resize by Standard Increments has it: the nearest within the limits at which a
// side shelf holds a whole number of tray icons across, or a top or bottom one of rows of tasks.
int standardThickness(int thickness, Qt::Edge edge);

// What the widget in a slot asks for along the shelf, at the shelf's thickness.
struct SlotLengths {
    int natural = 0;
    int minimum = 0;
    bool wantsSpare = false;
};

// Stacks the slots down `area`, `gaps[i]` apart between slot i and the next. Spare height goes
// to those that want it; short of room, slots shrink toward their minimum, those that want spare
// first, and slots that do not fit even then run past the bottom.
std::vector<QRect> layoutSlots(
    const QRect& area, std::span<const int> gaps, std::span<const SlotLengths> slotLengths);

// The indices of the slots in `rects` that run past the bottom of `area`.
std::vector<std::size_t> cutOffSlots(const QRect& area, std::span<const QRect> rects);
