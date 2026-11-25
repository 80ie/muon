#pragma once

#include "widgets/worldlayout.h"
#include "x11/pages.h"

class QPainter;
struct Palette;

// World View's pane as Photon draws it, in `pane`, which `layout` was made for.
void paintWorld(QPainter& p, const QRect& pane, const Palette& palette, const World& world,
    const WorldLayout& layout);
