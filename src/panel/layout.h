#pragma once

#include "paint/bevel.h"
#include "paint/side.h"

#include <QMargins>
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
    return isHorizontal(edge) ? ThicknessLimits { 32, 136 } : ThicknessLimits { 98, 420 };
}

// A closed shelf is its ridge alone.
constexpr int closedThickness = paint::frameWidth;

// `thickness` as Resize by Standard Increments has it: the nearest within the limits at which a
// side shelf holds a whole number of tray icons across, or a top or bottom one of rows of tasks.
int standardThickness(int thickness, Qt::Edge edge);

// The thickness of a shelf whose ridge is dragged to `thickness`: closed where that is nearer than
// the least it can be open.
int draggedThickness(int thickness, Qt::Edge edge, bool standardIncrements);

// The part of `screen` that the shelf on `edge` lies along its edge of, where `shelves` is how
// thick the shelf on each edge is. One that lies as `corners` has it all, and any other stands
// between those, over the ridges of the open ones.
QRect shelfRoom(
    Qt::Edge edge, const QRect& screen, const QMargins& shelves, Qt::Orientation corners);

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
