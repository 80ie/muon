#pragma once

#include "x11/client.h"

#include <QRect>
#include <QSize>

#include <vector>

// Every height the tasks widget is built from, in pixels.
constexpr int rowHeight = 25;
constexpr int smallestTile = 32;
constexpr int largestTile = 136;
// A trough in its row: its margin from the sides and from the slat's bottom, the gap under the
// title, and the thumbnail's inset in it.
constexpr int troughMargin = 6;
constexpr int troughTop = 4;
constexpr int troughInset = 4;
// What a thumbnail's trough adds to its row.
constexpr int thumbnailPadding = troughTop + 2 * troughInset + troughMargin;
// Between the tiles and the rows: plain face.
constexpr int sectionGap = 4;

struct TaskSettings {
    int tile = 48;
    int thumbnailHeight = 136;
    int thumbnailFloor = 64;
    bool pinnedAtBottom = false;
    bool minimizedAtBottom = false;
};

// Pinned windows, then the others, then minimized ones, each in the order given.
std::vector<Client> taskOrder(std::vector<Client> clients);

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
// each row's tiles splitting the width.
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

// Where the strip and the rows lie in a widget of `size`; either has no height when it holds
// nothing.
TaskAreas taskAreas(QSize size, const TaskCounts& counts, const TaskSettings& settings);

TaskFit fitTasks(QSize size, const TaskCounts& counts, const TaskSettings& settings);
int naturalHeight(int width, const TaskCounts& counts, const TaskSettings& settings);
int minimumHeight(int width, const TaskCounts& counts, const TaskSettings& settings);

// The windows among `tasks` whose captures show when only `count` can.
std::vector<quint32> keptThumbnails(const std::vector<Client>& tasks, int count);
