#pragma once

#include "windows/client.h"

#include <QPoint>
#include <QRect>
#include <QSize>

#include <span>
#include <vector>

// The pages of a window manager's virtual desktop, across and down.
struct PageGrid {
    int columns = 1;
    int rows = 1;

    bool operator==(const PageGrid&) const = default;
};

struct WorldWindow {
    // In the desktop's own coordinates, as the screen sees it when the viewport is at 0,0.
    QRect area;
    bool focused = false;
    quint32 window = 0;

    bool operator==(const WorldWindow&) const = default;
};

// What World View draws: the pages of the desk in view, which part of them the screen shows, and
// the windows on that desk.
struct World {
    // The screen, which is one page.
    QSize page { 1, 1 };
    PageGrid grid;
    // Where the screen's top left lies in the desktop. Off the grid after a scroll.
    QPoint viewport;
    // Bottom to top.
    std::vector<WorldWindow> windows;

    bool operator==(const World&) const = default;
};

// The pages in a desktop `desktop` pixels across, a page being `page` pixels: at least one each
// way.
PageGrid pageGrid(QSize desktop, QSize page);

// The page, as column and row, that holds the middle of `area`; the nearest page if that lies
// outside the grid.
QPoint pageOf(const QRect& area, QSize page, PageGrid grid);

// The windows World View draws, bottom to top: on `desktop` or every desktop, not minimized or
// skipping the taskbar. `stacking` runs bottom to top; windows it lacks go below, in list order.
// Areas are moved by `viewport` out of the screen's coordinates into the desktop's.
std::vector<WorldWindow> worldWindows(const std::vector<Client>& clients,
    std::span<const quint32> stacking, quint32 desktop, QPoint viewport);

// Whether `next` is `shown` with two or more of its windows moved by one offset and the viewport
// where it was: a page switch read after fvwm has moved the windows and before it writes the
// viewport, which shows them a page off.
bool awaitsViewport(const World& shown, const World& next);
