#include "widgets/taskrow.h"

#include <algorithm>

namespace {

struct Grid {
    // The rows of buttons, and the height they span with the pixels between them.
    int rows;
    int band;
    int tileRows;
    // The tallest tile's side, which every tile column is as wide as.
    int tileSide;
    // The tile columns' width, each with the pixel after it.
    int tiles;
    int buttons;
    int buttonColumns;
};

Grid grid(int height, const TaskCounts& counts, const TaskSettings& settings, int buttonHeight)
{
    const int rows = std::max(1, (height - 1) / rowHeight(buttonHeight));
    const int band = rows * rowHeight(buttonHeight) - 1;
    const int tileRows = std::max(1, (band + 1) / (settings.tile + 1));
    const int tileSide = (band + tileRows) / tileRows - 1;
    const int tiles = (counts.pinned + tileRows - 1) / tileRows * (tileSide + 1);
    const int buttons = counts.rows + counts.thumbnails;
    return { rows, band, tileRows, tileSide, tiles, buttons, (buttons + rows - 1) / rows };
}

} // namespace

TaskRow taskRow(
    QSize size, const TaskCounts& counts, const TaskSettings& settings, int buttonHeight)
{
    const Grid g = grid(size.height(), counts, settings, buttonHeight);
    TaskRow row;
    const int shared = g.band - (g.tileRows - 1);
    for (int i = 0; i < counts.pinned; ++i) {
        const int down = i % g.tileRows;
        const int top = down * shared / g.tileRows;
        const int side = (down + 1) * shared / g.tileRows - top;
        row.tiles.emplace_back(1 + i / g.tileRows * (g.tileSide + 1), 1 + top + down, side, side);
    }
    const int left = 1 + g.tiles;
    const int width
        = g.buttons ? std::clamp((size.width() - left) / g.buttonColumns - 1, 0, widestButton) : 0;
    for (int i = 0; i < g.buttons; ++i)
        row.buttons.emplace_back(left + i / g.rows * (width + 1),
            1 + i % g.rows * rowHeight(buttonHeight), width, buttonHeight);
    return row;
}

int taskRowWidth(
    int height, const TaskCounts& counts, const TaskSettings& settings, int buttonHeight)
{
    const Grid g = grid(height, counts, settings, buttonHeight);
    return 1 + g.tiles + g.buttonColumns * (widestButton + 1);
}

int minimumTaskRowWidth(
    int height, const TaskCounts& counts, const TaskSettings& settings, int buttonHeight)
{
    const Grid g = grid(height, counts, settings, buttonHeight);
    return 1 + g.tiles + (g.buttons ? smallestButton + 1 : 0);
}
