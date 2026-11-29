#include "widgets/worldlayout.h"

#include <algorithm>

namespace {

// The pane's rows and columns round the grid: the bevel, then on the left and top two of pane,
// the etch and the outline, and on the right and bottom the outline, the etch and three of pane.
constexpr int leftEdge = 5;
constexpr int rightEdge = 6;
constexpr int topEdge = leftEdge;
constexpr int bottomEdge = rightEdge;

int floorDivide(int number, int by) { return number / by - (number % by < 0); }

// Where the page-relative coordinate `at` along an axis starts in the grid: a cell's inside is a
// pixel in from its edge, and a page maps onto it.
int along(int origin, int cell, int pageSize, int at)
{
    const int page = floorDivide(at, pageSize);
    const int offset = at - page * pageSize;
    return origin + 2 + page * (cell + 1) + offset * std::max(0, cell - 2) / pageSize;
}

// along()'s inverse: the first coordinate it puts at `at`, or for the ring and lattice the edge of
// the page.
int back(int origin, int cell, int pageSize, int at)
{
    const int inside = std::max(1, cell - 2);
    const int page = floorDivide(at - origin - 2, cell + 1);
    const int offset = std::clamp(at - origin - 2 - page * (cell + 1), 0, inside);
    return page * pageSize + (offset * pageSize + inside - 1) / inside;
}

// Photon's World View draws no windows in cells under this side.
constexpr int framesFromCell = 18;
constexpr int iconSize = 16;

} // namespace

bool showsWindows(const WorldLayout& layout, WorldFrames frames)
{
    return frames == WorldFrames::Always
        || (frames == WorldFrames::BySize && layout.cell >= framesFromCell);
}

std::optional<QRect> worldIconRect(const QRect& window)
{
    const QRect body = window.adjusted(2, 3, -2, -2);
    if (body.width() < iconSize || body.height() < iconSize)
        return std::nullopt;
    return QRect(body.left() + (body.width() - iconSize) / 2,
        body.top() + (body.height() - iconSize) / 2, iconSize, iconSize);
}

WorldLayout worldLayout(int width, PageGrid grid, QSize page)
{
    WorldLayout layout;
    layout.pages = grid;
    layout.page = page.expandedTo({ 1, 1 });
    const int lines = grid.columns + 1;
    layout.cell = std::max(1, (width - leftEdge - rightEdge - lines) / grid.columns);
    const int across = grid.columns * layout.cell + lines;
    const int down = grid.rows * layout.cell + grid.rows + 1;
    const int spare = std::max(0, width - leftEdge - rightEdge - across);
    layout.grid = QRect(leftEdge + spare / 2, topEdge, across, down);
    layout.height = topEdge + down + bottomEdge;
    return layout;
}

QRect worldCell(const WorldLayout& layout, QPoint page)
{
    const int stride = layout.cell + 1;
    return QRect(layout.grid.left() + 1 + page.x() * stride,
        layout.grid.top() + 1 + page.y() * stride, layout.cell, layout.cell);
}

std::optional<QPoint> worldPageAt(const WorldLayout& layout, QPoint at)
{
    if (!layout.grid.contains(at))
        return std::nullopt;
    const int stride = layout.cell + 1;
    const QPoint page(
        (at.x() - layout.grid.left()) / stride, (at.y() - layout.grid.top()) / stride);
    if (page.x() >= layout.pages.columns || page.y() >= layout.pages.rows)
        return std::nullopt;
    return page;
}

QRect worldArea(const WorldLayout& layout, const QRect& area)
{
    const int cell = layout.cell;
    const QPoint origin = layout.grid.topLeft();
    return QRect(QPoint(along(origin.x(), cell, layout.page.width(), area.left()),
                     along(origin.y(), cell, layout.page.height(), area.top())),
        QPoint(along(origin.x(), cell, layout.page.width(), area.right()),
            along(origin.y(), cell, layout.page.height(), area.bottom())));
}

QRect worldViewport(const WorldLayout& layout, QPoint viewport)
{
    return worldArea(layout, QRect(viewport, layout.page)).adjusted(-1, -1, 1, 1);
}

QPoint worldPoint(const WorldLayout& layout, QPoint at)
{
    return QPoint(back(layout.grid.left(), layout.cell, layout.page.width(), at.x()),
        back(layout.grid.top(), layout.cell, layout.page.height(), at.y()));
}

std::optional<WorldWindow> worldWindowAt(
    const WorldLayout& layout, std::span<const WorldWindow> windows, QPoint at)
{
    if (!layout.grid.contains(at))
        return std::nullopt;
    const auto hit = std::ranges::find_if(windows.rbegin(), windows.rend(),
        [&](const WorldWindow& window) { return worldArea(layout, window.area).contains(at); });
    if (hit == windows.rend())
        return std::nullopt;
    return *hit;
}
