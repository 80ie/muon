#include "widgets/worldpaint.h"
#include "paint/bevel.h"
#include "palette/palette.h"

#include <QPainter>

#include <algorithm>

namespace {

// How far a window's title row and body lie from its rim.
constexpr int windowShade = 40;

// `base` with `quarters` quarters of `over` mixed in.
QColor fade(const QColor& base, const QColor& over, int quarters)
{
    const auto channel
        = [quarters](int from, int to) { return (from * (4 - quarters) + to * quarters) / 4; };
    return QColor(channel(base.red(), over.red()), channel(base.green(), over.green()),
        channel(base.blue(), over.blue()));
}

// A border, a rim, a title row and a body, as many as fit.
void paintWindow(
    QPainter& p, const Palette& palette, const QRect& area, bool focused, const QImage& icon)
{
    const WorldWindowColors colors = worldWindowColors(palette, focused);
    p.fillRect(area, colors.border);
    const QRect inside = area.adjusted(1, 1, -1, -1);
    if (inside.isEmpty())
        return;
    p.fillRect(inside, colors.rim);
    const QRect text = inside.adjusted(1, 1, -1, -1);
    if (text.isEmpty())
        return;
    p.fillRect(text, colors.body);
    p.fillRect(text.left(), text.top(), text.width(), 1, colors.title);
    const std::optional<QRect> box = worldIconRect(area);
    if (!icon.isNull() && box) {
        const QSizeF size = icon.deviceIndependentSize();
        p.drawImage(QPointF(box->left() + (box->width() - size.width()) / 2,
                        box->top() + (box->height() - size.height()) / 2),
            icon);
    }
}

} // namespace

WorldWindowColors worldWindowColors(const Palette& palette, bool focused)
{
    const WorldWindowColors colors { palette.outline, palette.window,
        shade(palette.window, -windowShade), shade(palette.window, windowShade) };
    if (focused)
        return colors;
    return { fade(palette.desk, colors.border, 2), fade(palette.desk, colors.rim, 1),
        fade(palette.desk, colors.title, 1), fade(palette.desk, colors.body, 1) };
}

void paintWorld(QPainter& p, const QRect& pane, const Palette& palette, const World& world,
    const WorldLayout& layout, WorldFrames frames, const QHash<quint32, QImage>& icons,
    std::optional<WorldLift> lift)
{
    p.fillRect(pane, palette.sunk);
    paint::box(p, pane, palette, palette.sunk);
    paint::rim(p, layout.grid.adjusted(-2, -2, 2, 2), palette);
    p.setPen(palette.outline);
    p.drawRect(layout.grid.adjusted(-1, -1, 0, 0));
    p.fillRect(layout.grid, palette.lattice);

    const QPoint current = pageOf(QRect(world.viewport, world.page), world.page, world.grid);
    for (int row = 0; row < world.grid.rows; ++row)
        for (int column = 0; column < world.grid.columns; ++column)
            p.fillRect(worldCell(layout, { column, row }),
                QPoint(column, row) == current ? palette.currentDesk : palette.desk);
    p.drawRect(worldViewport(layout, world.viewport).adjusted(0, 0, -1, -1));

    if (!showsWindows(layout, frames))
        return;
    const auto draw = [&](const WorldWindow& window, QPoint offset) {
        paintWindow(p, palette, worldArea(layout, window.area).translated(offset), window.focused,
            icons.value(window.window));
    };
    p.save();
    p.setClipRect(layout.grid);
    for (const WorldWindow& window : world.windows)
        if (!lift || window.window != lift->window)
            draw(window, { });
    const auto lifted = lift ? std::ranges::find(world.windows, lift->window, &WorldWindow::window)
                             : world.windows.end();
    if (lifted != world.windows.end())
        draw(*lifted, lift->offset);
    p.restore();
}
