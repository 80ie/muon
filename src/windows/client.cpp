#include "windows/client.h"
#include "windows/appicons.h"

#include <algorithm>
#include <cstring>
#include <ranges>
#include <utility>

bool isShown(const Client& client, const QRect& screen, quint32 desktop)
{
    return !client.skipTaskbar && (client.desktop == desktop || client.desktop == allDesktops)
        && client.geometry.intersects(screen);
}

bool isOnTop(quint32 window, const std::vector<Client>& shown, std::span<const quint32> stacking)
{
    const auto isListed = [&shown](quint32 w) {
        const auto client = std::ranges::find(shown, w, &Client::window);
        return client != shown.end() && !client->minimized;
    };
    const auto topFirst = stacking | std::views::reverse;
    const auto top = std::ranges::find_if(topFirst, isListed);
    return top != topFirst.end() && *top == window;
}

std::vector<QImage> decodeIcons(std::span<const quint32> value)
{
    std::vector<QImage> icons;
    while (value.size() >= 2) {
        const quint32 width = value[0];
        const quint32 height = value[1];
        value = value.subspan(2);
        if (width == 0 || height == 0 || quint64(width) * height > value.size())
            break;
        QImage image(int(width), int(height), QImage::Format_ARGB32);
        for (quint32 y = 0; y < height; ++y)
            std::memcpy(image.scanLine(int(y)), value.data() + y * width, width * sizeof(quint32));
        icons.push_back(std::move(image));
        value = value.subspan(width * height);
    }
    return icons;
}

QImage iconFor(const std::vector<QImage>& icons, QSize box)
{
    const auto fits = [box](const QImage& icon) {
        return icon.width() <= box.width() && icon.height() <= box.height();
    };
    const auto area = [](const QImage& icon) { return icon.width() * icon.height(); };
    auto fitting = icons | std::views::filter(fits);
    if (!fitting.empty())
        return *std::ranges::max_element(fitting, { }, area);
    return icons.empty() ? QImage() : *std::ranges::min_element(icons, { }, area);
}

bool prefersThemeIcon(const Client& client, QSize box, bool always)
{
    const auto reaches = [box](const QImage& icon) {
        return icon.width() >= box.width() || icon.height() >= box.height();
    };
    return !client.themeIcon.isEmpty() && (always || std::ranges::none_of(client.icons, reaches));
}

QImage iconImage(const Client& client, QSize room, bool themeIcons)
{
    QImage icon = prefersThemeIcon(client, room, themeIcons)
        ? appIcon(client.themeIcon).pixmap(room, 1).toImage()
        : iconFor(client.icons, room);
    if (icon.width() > room.width() || icon.height() > room.height())
        icon = icon.scaled(room, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    return icon;
}
