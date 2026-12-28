#include "panel/render.h"
#include "media/player.h"
#include "media/pulse.h"
#include "palette/palette.h"
#include "panel/config.h"
#include "panel/panel.h"
#include "sdk/itemplugin.h"
#include "sdk/services.h"
#include "widgets/catalog.h"
#include "widgets/itemstore.h"
#include "widgets/shelfwidget.h"
#include "windows/client.h"
#include "windows/pages.h"

#include <QDateTime>
#include <QPainter>

using namespace Qt::StringLiterals;

namespace {

constexpr int height = 1000;
constexpr QSize screen(1600, 900);

// An icon or a capture: a body with a bar across its top, in palette colors so that the render
// follows the palette.
QImage cannedImage(QSize size, const QColor& body, const QColor& bar)
{
    QImage image(size, QImage::Format_RGB32);
    image.fill(body);
    QPainter p(&image);
    p.fillRect(0, 0, size.width(), size.height() / 5, bar);
    return image;
}

std::vector<Client> cannedTasks(const Palette& palette)
{
    const auto task = [&palette](quint32 window, const QString& title, const QColor& color) {
        Client client;
        client.window = window;
        client.title = title;
        client.icons = { cannedImage(QSize(16, 16), color, palette.ink) };
        return client;
    };
    std::vector<Client> tasks { task(1, u"Mail — Inbox (3)"_s, palette.selection),
        task(2, u"Terminal"_s, palette.tone(-6)), task(3, u"Music"_s, palette.fill),
        task(4, u"notes.txt — Editor"_s, palette.tone(4)),
        task(5, u"A title long enough to run out of room"_s, palette.desk),
        task(6, u"Calculator"_s, palette.tone(-2)), task(7, u"Downloads"_s, palette.fill) };
    const QSize capture(320, 200);
    tasks[0].pinned = true;
    tasks[1].focused = true;
    tasks[2].pinned = true;
    tasks[5].minimized = true;
    tasks[5].minimizedOrder = 2;
    tasks[5].thumbnail = cannedImage(capture, palette.tone(3), palette.tone(-5));
    tasks[6].minimized = true;
    tasks[6].minimizedOrder = 1;
    return tasks;
}

// Three by three pages, the screen on the middle one, a window straddling two pages and one
// focused.
World cannedWorld()
{
    World world;
    world.page = screen;
    world.grid = { 3, 3 };
    world.viewport = { screen.width(), screen.height() };
    world.windows = { { QRect(160, 120, 900, 600), false }, { QRect(1740, 1000, 760, 480), false },
        { QRect(3000, 1100, 900, 500), false }, { QRect(2000, 1160, 900, 560), true } };
    return world;
}

// Paused, so that the trackbar does not follow the clock.
std::vector<Player> cannedPlayers()
{
    Player player;
    player.service = u"org.mpris.MediaPlayer2.vlc"_s;
    player.identity = u"VLC media player"_s;
    player.playback = Playback::Paused;
    player.title = u"Roygbiv"_s;
    player.artist = u"Boards of Canada"_s;
    player.length = std::chrono::seconds(151);
    player.position = std::chrono::seconds(60);
    player.canControl = true;
    player.canGoNext = true;
    player.canSeek = true;
    return { player };
}

Sinks cannedSinks()
{
    return { { { u"analog"_s, u"Built-in Audio Analog Stereo"_s, 0.6, false },
                 { u"hdmi"_s, u"HDMI Output"_s, 1, false } },
        u"analog"_s };
}

QImage cannedArt(const Palette& palette)
{
    QImage image(300, 300, QImage::Format_RGB32);
    QPainter p(&image);
    const QColor rings[] { palette.desk, palette.tone(-6), palette.fill, palette.desk };
    for (int i = 0; i < 4; ++i)
        p.fillRect(image.rect().adjusted(i * 38, i * 38, -i * 38, -i * 38), rings[i]);
    return image;
}

} // namespace

QImage renderPanel(const Palette& palette, const Config& config, const Catalog& catalog)
{
    const QDateTime time(QDate(2026, 11, 13), QTime(9, 41));

    Services offline(nullptr);
    // The panel writes where windows were, though this one has none.
    Config own = config;
    Panel panel(palette, catalog, own, [&](const QString& id, QWidget* parent) {
        auto* store = new ItemStore(id, config.settings(id), parent);
        const QString type = config.typeOf(id);
        ShelfWidget* widget = catalog.create(type, { palette, store, offline, parent });
        if (!widget)
            return widget;
        // The items are plug-ins, so their setters are reached by name, not by type.
        const auto set = [widget, &id](const char* setter, const auto& data) {
            if (!QMetaObject::invokeMethod(widget, setter, data))
                qWarning("%s: no %s", qUtf8Printable(id), setter);
        };
        if (type == u"clock")
            set("setTime", time);
        else if (type == u"tasks")
            set("setClients", cannedTasks(palette));
        else if (type == u"worldview")
            set("setWorld", cannedWorld());
        else if (type == u"media") {
            set("setPlayers", cannedPlayers());
            set("setArt", cannedArt(palette));
        } else if (type == u"sound")
            set("setSinks", cannedSinks());
        return widget;
    });
    const auto& [edge, shelf] = *config.shelves.begin();
    panel.setSide(edge);
    panel.setThickness(shelf.thickness(edge));
    panel.setSpacing(shelf.spacing);
    panel.setWorkspaceFont(config.font);
    panel.arrange(shelf.items, { });
    const int thickness = panel.thickness();
    panel.resize(isHorizontal(edge) ? QSize(screen.width(), thickness) : QSize(thickness, height));
    return panel.grab().toImage();
}
