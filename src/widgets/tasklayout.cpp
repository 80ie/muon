#include "widgets/tasklayout.h"
#include "sdk/fontgroup.h"
#include "widgets/itemstore.h"

#include <algorithm>
#include <ranges>

using namespace Qt::StringLiterals;

namespace {

bool captured(const Client& client)
{
    return client.minimized && !client.pinned && !client.thumbnail.isNull();
}

int gridHeight(int pinned, int width, int tile)
{
    const int columns = tileColumns(width, tile);
    return pinned ? (pinned + columns - 1) / columns * (tile + 1) : 0;
}

int foot(const TaskCounts& counts) { return counts.pinned + counts.rows + counts.thumbnails > 0; }

int listHeight(const TaskCounts& counts, int buttonHeight, int thumbnails, int thumbnailHeight)
{
    return (counts.rows + counts.thumbnails) * rowHeight(buttonHeight)
        + thumbnails * (thumbnailPadding + thumbnailHeight);
}

} // namespace

TaskSettings readTaskSettings(ItemStore& store)
{
    store.remove({ u"pinnedAtBottom"_s, u"minimizedAtBottom"_s });
    TaskSettings settings;
    settings.taskHeight
        = store.integer(u"taskHeight"_s, smallestTask, largestTask).value_or(settings.taskHeight);
    settings.tile = store.integer(u"tile"_s, 1).value_or(settings.tile);
    settings.thumbnailHeight = store.integer(u"thumbnail"_s, 1).value_or(settings.thumbnailHeight);
    settings.thumbnailFloor = store.integer(u"floor"_s, 1).value_or(settings.thumbnailFloor);
    settings.themeIcons = store.flag(u"themeIcons"_s).value_or(settings.themeIcons);
    settings.titleFont = readFont(store, u"title"_s);
    return settings;
}

std::vector<Client> taskOrder(std::vector<Client> clients, bool minimizedLast)
{
    std::ranges::stable_sort(clients, { }, [minimizedLast](const Client& client) {
        return client.pinned ? 0 : client.minimized && minimizedLast ? 2 : 1;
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

int tileColumns(int width, int tile) { return std::max(1, (width - 1) / (tile + 1)); }

std::vector<QRect> tileRects(int pinned, int width, int tile)
{
    const int columns = tileColumns(width, tile);
    const int rows = (pinned + columns - 1) / columns;
    std::vector<QRect> rects;
    for (int row = 0; row < rows; ++row) {
        const int across = pinned / rows + (row < pinned % rows ? 1 : 0);
        const int room = width - 1 - across;
        for (int i = 0; i < across; ++i) {
            const int left = i * room / across;
            rects.emplace_back(
                1 + i + left, 1 + row * (tile + 1), (i + 1) * room / across - left, tile);
        }
    }
    return rects;
}

TaskAreas taskAreas(QSize size, const TaskCounts& counts, const TaskSettings& settings)
{
    const int strip = gridHeight(counts.pinned, size.width(), settings.tile);
    const int rows = counts.rows + counts.thumbnails > 0 ? size.height() - strip - foot(counts) : 0;
    return { QRect(0, 0, size.width(), strip), QRect(0, strip, size.width(), rows) };
}

TaskFit fitTasks(
    QSize size, const TaskCounts& counts, const TaskSettings& settings, int buttonHeight)
{
    const int room = size.height() - foot(counts)
        - gridHeight(counts.pinned, size.width(), settings.tile)
        - listHeight(counts, buttonHeight, 0, 0);
    const int floor = std::min(settings.thumbnailFloor, settings.thumbnailHeight);
    for (int kept = counts.thumbnails; kept > 0; --kept) {
        const int each = std::min(settings.thumbnailHeight, room / kept - thumbnailPadding);
        if (each >= floor)
            return { each, kept, listHeight(counts, buttonHeight, kept, each), false };
    }
    return { 0, 0, listHeight(counts, buttonHeight, 0, 0), room < 0 };
}

int naturalHeight(
    int width, const TaskCounts& counts, const TaskSettings& settings, int buttonHeight)
{
    return foot(counts) + gridHeight(counts.pinned, width, settings.tile)
        + listHeight(counts, buttonHeight, counts.thumbnails, settings.thumbnailHeight);
}

int minimumHeight(
    int width, const TaskCounts& counts, const TaskSettings& settings, int buttonHeight)
{
    return foot(counts) + gridHeight(counts.pinned, width, settings.tile)
        + std::min(counts.rows + counts.thumbnails, 1) * rowHeight(buttonHeight);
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
