#pragma once

#include "paint/font.h"
#include "windows/client.h"

#include <QRect>
#include <QSize>

#include <vector>

class ItemStore;

// Every height the tasks widget is built from, in pixels, but a button's, which the widget chooses.
// Each button has a line of face above it and the last has one below.
constexpr int rowHeight(int buttonHeight) { return buttonHeight + 1; }
constexpr int smallestTask = 22;
constexpr int largestTask = 64;
constexpr int smallestTile = 22;
constexpr int largestTile = 136;
// A thumbnail's box in its button: its distance from the sides and from the bottom, where the
// minimized mark sits. The box is 1 px of outline round the capture.
constexpr int thumbnailSide = 5;
constexpr int thumbnailBelow = 8;
// What a thumbnail and its box add to its row: a pixel under the title, the outline, the margin.
constexpr int thumbnailPadding = 1 + 2 + thumbnailBelow;

struct TaskSettings {
    // A row's button at the shelf's default font; a taller title font grows it.
    int taskHeight = 24;
    int tile = 32;
    int thumbnailHeight = 136;
    int thumbnailFloor = 80;
    bool themeIcons = false;
    paint::FontParts titleFont { };

    bool operator==(const TaskSettings&) const = default;
};

// The settings the store holds, the defaults for what it does not. Drops the keys an older tasks
// widget wrote.
TaskSettings readTaskSettings(ItemStore& store);

// Pinned windows, then the others, each in the order given. With `minimizedLast`, as in a column,
// minimized ones follow the rest.
std::vector<Client> taskOrder(std::vector<Client> clients, bool minimizedLast);

struct TaskCounts {
    int pinned = 0;
    // Listed windows, minimized ones without a capture among them.
    int rows = 0;
    // Minimized windows with a capture.
    int thumbnails = 0;
};

TaskCounts countTasks(const std::vector<Client>& tasks);

int tileColumns(int width, int tile);
// The pinned windows' tiles in a strip `width` wide, rows `tile` high from its top: as many rows
// as tileColumns needs, earlier rows taking one more tile when they do not share evenly, and
// each row's tiles splitting the width less a pixel of face on each side and between them.
std::vector<QRect> tileRects(int pinned, int width, int tile);

struct TaskFit {
    int thumbnailHeight = 0;
    // How many of the minimized windows with a capture show it: the most recently minimized.
    int thumbnails = 0;
    int listHeight = 0;
    bool scrolls = false;

    bool operator==(const TaskFit&) const = default;
};

struct TaskAreas {
    QRect tiles;
    QRect rows;
};

// Where the strip and the rows lie in a widget of `size`, the last line of face below both; either
// has no height when it holds nothing.
TaskAreas taskAreas(QSize size, const TaskCounts& counts, const TaskSettings& settings);

// The heights below are for buttons `buttonHeight` tall.
TaskFit fitTasks(
    QSize size, const TaskCounts& counts, const TaskSettings& settings, int buttonHeight);
int naturalHeight(
    int width, const TaskCounts& counts, const TaskSettings& settings, int buttonHeight);
int minimumHeight(
    int width, const TaskCounts& counts, const TaskSettings& settings, int buttonHeight);

// The windows among `tasks` whose captures show when only `count` can.
std::vector<quint32> keptThumbnails(const std::vector<Client>& tasks, int count);
