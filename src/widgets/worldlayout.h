#pragma once

#include "x11/pages.h"

#include <QPoint>
#include <QRect>

#include <optional>

// Where the parts of World View go in a pane, in the pane's own coordinates. The pane is a raised
// box on a sunk base; inside it an etch, an outline, and the lattice with a square cell for each
// page. Photon's, at 129 pixels wide: 3x3 cells of 38.
struct WorldLayout {
    // A cell's side.
    int cell = 1;
    // The lattice, its lines round the outside included, and what it holds. The outline lies a
    // pixel outside it and the etch two.
    QRect grid;
    // The pane's height: as tall as the grid needs.
    int height = 0;
    PageGrid pages;
    QSize page { 1, 1 };
};

// The pane `width` wide for the pages of `grid`, each `page` large: the cells are as big as fit
// across, and the grid stands in the middle of any room left over. Too narrow for cells of a
// pixel, the grid runs over the pane.
WorldLayout worldLayout(int width, PageGrid grid, QSize page);

// The cell of the page at `column` and `row`.
QRect worldCell(const WorldLayout& layout, QPoint page);

// The page whose cell, or whose lattice line to the left and above, holds `at`.
std::optional<QPoint> worldPageAt(const WorldLayout& layout, QPoint at);

// `area`, in the desktop's coordinates, as the pixels it covers in the grid: scaled by cell and
// page into the inside of the cells, so that a page's area lies within its cell's outline.
QRect worldArea(const WorldLayout& layout, const QRect& area);

// The outline of the screen's place in the grid: a cell's own edge when the viewport is on a page,
// else the rectangle it covers.
QRect worldViewport(const WorldLayout& layout, QPoint viewport);
