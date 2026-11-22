#include "widgets/tasklayout.h"

#include <algorithm>
#include <ranges>

namespace {

bool captured(const Client& client)
{
    return client.minimized && !client.pinned && !client.thumbnail.isNull();
}

int gridHeight(int pinned, int width, int tile)
{
    const int columns = tileColumns(width, tile);
    return pinned ? (pinned + columns - 1) / columns * tile : 0;
}

int gap(const TaskCounts& counts)
{
    return counts.pinned > 0 && counts.rows + counts.thumbnails > 0 ? sectionGap : 0;
}

int listHeight(const TaskCounts& counts, int thumbnails, int thumbnailHeight)
{
    return (counts.rows + counts.thumbnails) * rowHeight
        + thumbnails * (thumbnailPadding + thumbnailHeight);
}

} // namespace

std::vector<Client> taskOrder(std::vector<Client> clients)
{
    std::ranges::stable_sort(clients, { }, [](const Client& client) {
        return client.pinned ? 0 : client.minimized ? 2 : 1;
    });
    return clients;
}

TaskCounts countTasks(const std::vector<Client>& tasks)
{
    TaskCounts counts;
    for (const Client& client : tasks)
        ++(client.pinned ? counts.pinned : captured(client) ? counts.thumbnails : counts.rows);
    return counts;
}

int tileColumns(int width, int tile) { return std::max(1, width / tile); }

std::vector<QRect> tileRects(int pinned, int width, int tile)
{
    const int columns = tileColumns(width, tile);
    const int rows = (pinned + columns - 1) / columns;
    std::vector<QRect> rects;
    for (int row = 0; row < rows; ++row) {
        const int across = pinned / rows + (row < pinned % rows ? 1 : 0);
        for (int i = 0; i < across; ++i) {
            const int left = i * width / across;
            rects.emplace_back(left, row * tile, (i + 1) * width / across - left, tile);
        }
    }
    return rects;
}

TaskAreas taskAreas(QSize size, const TaskCounts& counts, const TaskSettings& settings)
{
    const int strip = gridHeight(counts.pinned, size.width(), settings.tile);
    const int rows = counts.rows + counts.thumbnails > 0 ? size.height() - strip - gap(counts) : 0;
    if (settings.pinnedAtBottom)
        return { QRect(0, size.height() - strip, size.width(), strip),
            QRect(0, 0, size.width(), rows) };
    return { QRect(0, 0, size.width(), strip), QRect(0, size.height() - rows, size.width(), rows) };
}

TaskFit fitTasks(QSize size, const TaskCounts& counts, const TaskSettings& settings)
{
    const int room = size.height() - gap(counts)
        - gridHeight(counts.pinned, size.width(), settings.tile) - listHeight(counts, 0, 0);
    const int floor = std::min(settings.thumbnailFloor, settings.thumbnailHeight);
    for (int kept = counts.thumbnails; kept > 0; --kept) {
        const int each = std::min(settings.thumbnailHeight, room / kept - thumbnailPadding);
        if (each >= floor)
            return { each, kept, listHeight(counts, kept, each), false };
    }
    return { 0, 0, listHeight(counts, 0, 0), room < 0 };
}

int naturalHeight(int width, const TaskCounts& counts, const TaskSettings& settings)
{
    return gap(counts) + gridHeight(counts.pinned, width, settings.tile)
        + listHeight(counts, counts.thumbnails, settings.thumbnailHeight);
}

int minimumHeight(int width, const TaskCounts& counts, const TaskSettings& settings)
{
    return gap(counts) + gridHeight(counts.pinned, width, settings.tile)
        + std::min(counts.rows + counts.thumbnails, 1) * rowHeight;
}

std::vector<quint32> keptThumbnails(const std::vector<Client>& tasks, int count)
{
    std::vector<const Client*> candidates;
    for (const Client& client : tasks)
        if (captured(client))
            candidates.push_back(&client);
    std::ranges::sort(candidates, std::ranges::greater { }, &Client::minimizedOrder);
    std::vector<quint32> kept;
    for (const Client* client : candidates | std::views::take(count))
        kept.push_back(client->window);
    return kept;
}
