#include "windows/pages.h"

#include <algorithm>
#include <optional>

namespace {

int floorDivide(int number, int by)
{
    const int quotient = number / by;
    return quotient - (number % by < 0);
}

} // namespace

PageGrid pageGrid(QSize desktop, QSize page)
{
    if (page.isEmpty())
        return { };
    return { std::max(1, desktop.width() / page.width()),
        std::max(1, desktop.height() / page.height()) };
}

QPoint pageOf(const QRect& area, QSize page, PageGrid grid)
{
    const int column = floorDivide(area.x() + area.width() / 2, std::max(1, page.width()));
    const int row = floorDivide(area.y() + area.height() / 2, std::max(1, page.height()));
    return { std::clamp(column, 0, grid.columns - 1), std::clamp(row, 0, grid.rows - 1) };
}

std::vector<WorldWindow> worldWindows(const std::vector<Client>& clients,
    std::span<const quint32> stacking, quint32 desktop, QPoint viewport)
{
    std::vector<const Client*> order;
    for (const Client& client : clients)
        if (std::ranges::find(stacking, client.window) == stacking.end())
            order.push_back(&client);
    for (quint32 window : stacking) {
        const auto client = std::ranges::find(clients, window, &Client::window);
        if (client != clients.end())
            order.push_back(&*client);
    }
    std::vector<WorldWindow> windows;
    for (const Client* client : order)
        if (!client->minimized && !client->skipTaskbar
            && (client->desktop == desktop || client->desktop == allDesktops))
            windows.push_back(
                { client->geometry.translated(viewport), client->focused, client->window });
    return windows;
}

bool awaitsViewport(const World& shown, const World& next)
{
    if (next.viewport != shown.viewport || next.page != shown.page || next.grid != shown.grid)
        return false;
    std::optional<QPoint> offset;
    int moved = 0;
    for (const WorldWindow& window : next.windows) {
        const auto before = std::ranges::find(shown.windows, window.window, &WorldWindow::window);
        if (before == shown.windows.end() || before->area == window.area)
            continue;
        const QPoint by = window.area.topLeft() - before->area.topLeft();
        if (window.area.size() != before->area.size() || (offset && by != *offset))
            return false;
        offset = by;
        ++moved;
    }
    return moved >= 2;
}
