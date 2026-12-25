#pragma once

#include "widgets/tasklayout.h"

#include <QRect>
#include <QSize>

#include <vector>

// Photon's taskbar, on a shelf along the top or the bottom: pinned windows' square tiles at the
// left end, then a button for each other window, in as many rows as the height holds. Both fill
// down each column first. No window shows a capture.
constexpr int widestButton = 125;
// The narrowest button that still holds an icon whole: its slot and the slot's margins.
constexpr int smallestButton = 34;

struct TaskRow {
    std::vector<QRect> tiles;
    std::vector<QRect> buttons;
};

// The rects in a widget of `size`, its buttons `buttonHeight` tall and narrowed to fit its width.
TaskRow taskRow(
    QSize size, const TaskCounts& counts, const TaskSettings& settings, int buttonHeight);
// The width at which every button is as wide as it gets.
int taskRowWidth(
    int height, const TaskCounts& counts, const TaskSettings& settings, int buttonHeight);
// The tiles and one button's width: the rest of the buttons give way to the items after.
int minimumTaskRowWidth(
    int height, const TaskCounts& counts, const TaskSettings& settings, int buttonHeight);
