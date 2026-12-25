#pragma once

#include <QRect>

#include <span>
#include <vector>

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
