#include "wayland/kwinwindowmodel.h"

#include <KWayland/Client/connection_thread.h>
#include <KWayland/Client/plasmavirtualdesktop.h>
#include <KWayland/Client/plasmawindowmanagement.h>
#include <KWayland/Client/registry.h>

#include <QGuiApplication>
#include <QScreen>
#include <QStandardPaths>

#include <algorithm>
#include <iterator>
#include <ranges>
#include <utility>

using namespace KWayland::Client;

namespace {

// A change of page or focus arrives as several events, which one update should take in together.
constexpr int gatherMs = 5;

// Every output together, as KWin places windows. Empty while every output is off.
QRect screenArea() { return QGuiApplication::primaryScreen()->virtualGeometry(); }

QPoint originOf(int desktop, const World& world)
{
    return { desktop % world.grid.columns * world.page.width(),
        desktop / world.grid.columns * world.page.height() };
}

// Enters before it leaves: a window on no desktop is on every one.
void moveTo(PlasmaWindow& window, const PlasmaVirtualDesktop* desktop)
{
    if (!desktop)
        return;
    const QStringList before = window.plasmaVirtualDesktops();
    window.requestEnterVirtualDesktop(desktop->id());
    for (const QString& id : before)
        if (id != desktop->id())
            window.requestLeaveVirtualDesktop(id);
}

} // namespace

std::unique_ptr<KWinWindowModel> KWinWindowModel::open()
{
    const std::unique_ptr<ConnectionThread> connection(ConnectionThread::fromApplication());
    if (!connection)
        return nullptr;
    Registry registry;
    registry.create(connection.get());
    registry.setup();
    connection->roundtrip();
    const auto windows = registry.interface(Registry::Interface::PlasmaWindowManagement);
    const auto desktops = registry.interface(Registry::Interface::PlasmaVirtualDesktopManagement);
    if (windows.name == 0 || desktops.name == 0)
        return nullptr;
    return std::make_unique<KWinWindowModel>(
        std::unique_ptr<PlasmaWindowManagement>(
            registry.createPlasmaWindowManagement(windows.name, windows.version)),
        std::unique_ptr<PlasmaVirtualDesktopManagement>(
            registry.createPlasmaVirtualDesktopManagement(desktops.name, desktops.version)));
}

KWinWindowModel::KWinWindowModel(std::unique_ptr<PlasmaWindowManagement> windows,
    std::unique_ptr<PlasmaVirtualDesktopManagement> desktops)
    : m_management(std::move(windows))
    , m_desktops(std::move(desktops))
    , m_apps(readDesktopEntries(
          QStandardPaths::standardLocations(QStandardPaths::ApplicationsLocation)))
{
    m_update.setSingleShot(true);
    m_update.setInterval(gatherMs);
    connect(&m_update, &QTimer::timeout, this, &KWinWindowModel::update);
    connect(
        m_management.get(), &PlasmaWindowManagement::windowCreated, this, &KWinWindowModel::add);
    connect(m_management.get(), &PlasmaWindowManagement::stackingOrderUuidsChanged, this,
        &KWinWindowModel::schedule);
    connect(m_desktops.get(), &PlasmaVirtualDesktopManagement::desktopCreated, this,
        [this](const QString& id) {
            const PlasmaVirtualDesktop* desktop = m_desktops->getVirtualDesktop(id);
            connect(
                desktop, &PlasmaVirtualDesktop::outputEntered, this, &KWinWindowModel::schedule);
            schedule();
        });
    connect(m_desktops.get(), &PlasmaVirtualDesktopManagement::desktopRemoved, this,
        &KWinWindowModel::schedule);
    connect(m_desktops.get(), &PlasmaVirtualDesktopManagement::rowsChanged, this,
        &KWinWindowModel::schedule);
    const auto follow = [this](QScreen* screen) {
        connect(screen, &QScreen::virtualGeometryChanged, this, &KWinWindowModel::schedule,
            Qt::UniqueConnection);
        schedule();
    };
    connect(qGuiApp, &QGuiApplication::primaryScreenChanged, this, follow);
    follow(QGuiApplication::primaryScreen());
    // The other screens' virtual geometry changes with these, and none of them says so.
    connect(qGuiApp, &QGuiApplication::screenAdded, this, &KWinWindowModel::schedule);
    connect(qGuiApp, &QGuiApplication::screenRemoved, this, &KWinWindowModel::schedule);
}

KWinWindowModel::~KWinWindowModel() = default;

void KWinWindowModel::add(PlasmaWindow* window)
{
    const quint32 id = ++m_lastId;
    m_windows.emplace(id, window);
    m_clients.emplace_back().window = id;
    connect(window, &PlasmaWindow::unmapped, this, [this, id] { remove(id); });
    for (const auto signal : { &PlasmaWindow::iconChanged, &PlasmaWindow::appIdChanged,
             &PlasmaWindow::resourceNameChanged })
        connect(window, signal, this, [this, id] {
            readIcon(id);
            schedule();
        });
    for (const auto signal : { &PlasmaWindow::titleChanged, &PlasmaWindow::activeChanged,
             &PlasmaWindow::minimizedChanged, &PlasmaWindow::maximizedChanged,
             &PlasmaWindow::onAllDesktopsChanged, &PlasmaWindow::skipTaskbarChanged,
             &PlasmaWindow::geometryChanged })
        connect(window, signal, this, &KWinWindowModel::schedule);
    connect(window, &PlasmaWindow::plasmaVirtualDesktopEntered, this, &KWinWindowModel::schedule);
    connect(window, &PlasmaWindow::plasmaVirtualDesktopLeft, this, &KWinWindowModel::schedule);
    readIcon(id);
    schedule();
}

void KWinWindowModel::remove(quint32 id)
{
    m_windows.erase(id);
    std::erase_if(m_clients, [id](const Client& client) { return client.window == id; });
    schedule();
}

// KWin names a theme icon where it knows one, and sends the window's own only otherwise.
void KWinWindowModel::readIcon(quint32 id)
{
    Client& client = *find(id);
    const PlasmaWindow& window = *m_windows.at(id);
    const QIcon icon = window.icon();
    client.icons.clear();
    if (icon.name().isEmpty())
        for (const QSize& size : icon.availableSizes())
            client.icons.push_back(icon.pixmap(size, 1).toImage());
    client.themeIcon = iconName(m_apps, window.resourceName(), window.appId());
    if (client.themeIcon.isEmpty())
        client.themeIcon = icon.name();
}

void KWinWindowModel::read(Client& client)
{
    const PlasmaWindow& window = *m_windows.at(client.window);
    client.geometry = window.geometry().translated(-screenArea().topLeft());
    client.title = window.title();
    client.instance = window.resourceName();
    client.windowClass = window.appId();
    client.focused = window.isActive();
    if (window.isMinimized() && !client.minimized)
        client.minimizedOrder = ++m_minimizations;
    client.minimized = window.isMinimized();
    client.maximized = window.isMaximized();
    client.pinned = window.isOnAllDesktops();
    client.skipTaskbar = window.skipTaskbar();
    client.desktop = allDesktops;
    if (client.pinned)
        return;
    // A window can be on some of the desktops: then it counts as on the one in view, or the first.
    const QStringList on = window.plasmaVirtualDesktops();
    const QList<PlasmaVirtualDesktop*> desktops = m_desktops->desktops();
    const auto holds
        = [&on](const PlasmaVirtualDesktop* desktop) { return on.contains(desktop->id()); };
    const int current = currentDesktop();
    if (current < desktops.size() && holds(desktops[current]))
        client.desktop = quint32(current);
    else if (const auto first = std::ranges::find_if(desktops, holds); first != desktops.end())
        client.desktop = quint32(first - desktops.begin());
}

void KWinWindowModel::schedule()
{
    if (!m_update.isActive())
        m_update.start();
}

void KWinWindowModel::update()
{
    const QRect screen(QPoint(), screenArea().size());
    if (screen.isEmpty())
        return;
    for (Client& client : m_clients)
        read(client);
    std::vector<Client> shown;
    std::ranges::copy_if(m_clients, std::back_inserter(shown),
        [&](const Client& client) { return isShown(client, screen, quint32(currentDesktop())); });
    if (shown != m_shown) {
        m_shown = std::move(shown);
        emit changed();
    }
    World world = worldOf(screen.size());
    if (world != m_world) {
        m_world = std::move(world);
        emit worldChanged();
    }
}

// The desktops lie row by row, as in Plasma's own pager.
World KWinWindowModel::worldOf(QSize page) const
{
    const int count = std::max(1, int(m_desktops->desktops().size()));
    World world;
    world.page = page;
    world.grid.rows = std::clamp(int(m_desktops->rows()), 1, count);
    world.grid.columns = (count + world.grid.rows - 1) / world.grid.rows;
    world.viewport = originOf(currentDesktop(), world);
    const std::vector<quint32> order = stacking();
    for (int desktop = 0; desktop < count; ++desktop)
        std::ranges::move(
            worldWindows(m_clients, order, quint32(desktop), originOf(desktop, world)),
            std::back_inserter(world.windows));
    return world;
}

std::vector<quint32> KWinWindowModel::stacking() const
{
    std::vector<quint32> stacking;
    for (const QByteArray& uuid : m_management->stackingOrderUuids()) {
        const auto is = [&uuid](const auto& window) { return window.second->uuid() == uuid; };
        if (const auto window = std::ranges::find_if(m_windows, is); window != m_windows.end())
            stacking.push_back(window->first);
    }
    return stacking;
}

// Not the desktop that says it is active: KWin 6.8.4 starts on the one it was left on, and calls
// the first active until the next change.
int KWinWindowModel::currentDesktop() const
{
    const QString output = QGuiApplication::primaryScreen()->name();
    return std::max(
        0, int(m_desktops->desktops().indexOf(m_desktops->currentDesktopByOutputName(output))));
}

PlasmaVirtualDesktop* KWinWindowModel::desktopAt(QPoint page) const
{
    return m_desktops->desktops().value(page.y() * m_world.grid.columns + page.x());
}

Client* KWinWindowModel::find(quint32 id)
{
    const auto client = std::ranges::find(m_clients, id, &Client::window);
    return client == m_clients.end() ? nullptr : &*client;
}

void KWinWindowModel::toggle(quint32 window)
{
    const Client* client = find(window);
    if (!client)
        return;
    if (client->focused && isOnTop(window, m_shown, stacking()))
        minimize(window);
    else
        activate(window);
}

void KWinWindowModel::activate(quint32 window)
{
    if (find(window))
        m_windows.at(window)->requestActivate();
}

void KWinWindowModel::minimize(quint32 window)
{
    if (find(window) && !m_windows.at(window)->isMinimized())
        m_windows.at(window)->requestToggleMinimized();
}

void KWinWindowModel::close(quint32 window)
{
    if (find(window))
        m_windows.at(window)->requestClose();
}

void KWinWindowModel::setMaximized(quint32 window, bool maximized)
{
    if (find(window) && m_windows.at(window)->isMaximized() != maximized)
        m_windows.at(window)->requestToggleMaximized();
}

// KWin has a window that left its last desktop be on every one.
void KWinWindowModel::setPinned(quint32 window, bool pinned)
{
    if (!find(window))
        return;
    PlasmaWindow& target = *m_windows.at(window);
    if (!pinned)
        moveTo(target, m_desktops->desktops().value(currentDesktop()));
    else
        for (const QString& desktop : target.plasmaVirtualDesktops())
            target.requestLeaveVirtualDesktop(desktop);
}

void KWinWindowModel::showPage(QPoint page)
{
    if (PlasmaVirtualDesktop* desktop = desktopAt(page))
        desktop->requestEnterOutput(QGuiApplication::primaryScreen()->name());
}

void KWinWindowModel::focus(quint32 window) { activate(window); }

void KWinWindowModel::moveBy(quint32 window, QPoint by)
{
    const Client* client = find(window);
    if (!client || client->pinned)
        return;
    const QRect area = client->geometry.translated(originOf(int(client->desktop), m_world) + by);
    moveTo(*m_windows.at(window), desktopAt(pageOf(area, m_world.page, m_world.grid)));
}

void KWinWindowModel::carry(quint32 window)
{
    const Client* client = find(window);
    if (!client)
        return;
    PlasmaWindow& target = *m_windows.at(window);
    if (!client->pinned)
        moveTo(target, m_desktops->desktops().value(currentDesktop()));
    target.requestMove();
}
