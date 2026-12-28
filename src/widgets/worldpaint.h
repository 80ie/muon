#pragma once

#include "widgets/worldlayout.h"
#include "windows/pages.h"

#include <QColor>
#include <QHash>
#include <QImage>
#include <QPoint>

#include <optional>

class QPainter;
struct Palette;

// A window drawn `offset` pixels from its place and over the rest, as while it is dragged.
struct WorldLift {
    quint32 window = 0;
    QPoint offset;
};

// The parts of a window World View draws, from the outside in. An unfocused window is the
// focused one faded a quarter into the desk, its border half.
struct WorldWindowColors {
    QColor border;
    QColor rim;
    QColor title;
    QColor body;
};

WorldWindowColors worldWindowColors(const Palette& palette, bool focused);

// World View's pane as Photon draws it, in `pane`, which `layout` was made for: its windows as
// `frames` says, each with its icon from `icons`, by window id, where there is one.
void paintWorld(QPainter& p, const QRect& pane, const Palette& palette, const World& world,
    const WorldLayout& layout, WorldFrames frames, const QHash<quint32, QImage>& icons,
    std::optional<WorldLift> lift);
