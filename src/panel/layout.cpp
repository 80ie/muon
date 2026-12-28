#include "panel/layout.h"
#include "widgets/trayslot.h"

#include <algorithm>
#include <numeric>

namespace {

// Takes `amount` from the slots in `group` as evenly as their minimums allow, and returns
// what could not be taken.
int shrink(std::vector<int>& heights, std::span<const SlotLengths> slotLengths,
    std::vector<std::size_t> group, int amount)
{
    const auto room = [&](std::size_t i) { return heights[i] - slotLengths[i].minimum; };
    // Least room first, so that a share one slot cannot give falls to the rest.
    std::ranges::stable_sort(group, { }, room);
    int count = int(group.size());
    for (std::size_t i : group) {
        const int taken = std::min(room(i), (amount + count - 1) / count);
        heights[i] -= taken;
        amount -= taken;
        --count;
    }
    return amount;
}

} // namespace

int standardThickness(int thickness, Qt::Edge edge)
{
    // Photon steps every edge by the 26 px of a tray slot, which also hold a row of tasks. Across
    // a side shelf the icons have the tray's insets and its box round them.
    const int around
        = paint::frameWidth + (isHorizontal(edge) ? 0 : 2 * (trayInset + paint::boxEdge));
    const auto [least, most] = thicknessLimits(edge);
    const int steps = std::clamp(qRound(double(thickness - around) / traySlot),
        (least - around + traySlot - 1) / traySlot, (most - around) / traySlot);
    return steps * traySlot + around;
}

int draggedThickness(int thickness, Qt::Edge edge, bool standardIncrements)
{
    const auto [least, most] = thicknessLimits(edge);
    if (thickness < (closedThickness + least) / 2)
        return closedThickness;
    return standardIncrements ? standardThickness(thickness, edge)
                              : std::clamp(thickness, least, most);
}

QRect shelfRoom(
    Qt::Edge edge, const QRect& screen, const QMargins& shelves, Qt::Orientation corners)
{
    if (orientation(edge) == corners)
        return screen;
    const auto underRidge = [](int thickness) {
        return thickness > closedThickness ? thickness - paint::frameWidth : thickness;
    };
    if (isHorizontal(edge))
        return screen.adjusted(underRidge(shelves.left()), 0, -underRidge(shelves.right()), 0);
    return screen.adjusted(0, underRidge(shelves.top()), 0, -underRidge(shelves.bottom()));
}

std::vector<QRect> layoutSlots(
    const QRect& area, std::span<const int> gaps, std::span<const SlotLengths> slotLengths)
{
    std::vector<int> heights;
    std::vector<std::size_t> spare;
    std::vector<std::size_t> others;
    int left = area.height() - std::reduce(gaps.begin(), gaps.end());
    for (std::size_t i = 0; i < slotLengths.size(); ++i) {
        heights.push_back(slotLengths[i].natural);
        left -= slotLengths[i].natural;
        (slotLengths[i].wantsSpare ? spare : others).push_back(i);
    }

    if (left > 0 && !spare.empty()) {
        const int count = int(spare.size());
        for (int n = 0; n < count; ++n)
            heights[spare[n]] += left / count + (n < left % count ? 1 : 0);
    } else if (left < 0) {
        shrink(heights, slotLengths, others, shrink(heights, slotLengths, spare, -left));
    }

    std::vector<QRect> rects;
    int y = area.top();
    for (std::size_t i = 0; i < heights.size(); ++i) {
        rects.emplace_back(area.left(), y, area.width(), heights[i]);
        y += heights[i] + (i < gaps.size() ? gaps[i] : 0);
    }
    return rects;
}

std::vector<std::size_t> cutOffSlots(const QRect& area, std::span<const QRect> rects)
{
    std::vector<std::size_t> cut;
    for (std::size_t i = 0; i < rects.size(); ++i)
        if (rects[i].bottom() > area.bottom())
            cut.push_back(i);
    return cut;
}
