#include "x11/xwindowmodel.h"
#include "windows/trace.h"
#include "x11/connection.h"
#include "x11/reply.h"

#include <QStandardPaths>

#include <algorithm>
#include <ranges>

namespace {

// A change of page or focus arrives as events spread over a millisecond or two, which one update
// should take in together.
constexpr int gatherMs = 5;
// A world awaiting its viewport is held, at most this long: fvwm wrote the viewport 0.13 ms after
// the moves in the idle rig. A move of several windows by one offset shows this late.
constexpr int holdMs = 250;
constexpr quint32 clientEvents = XCB_EVENT_MASK_STRUCTURE_NOTIFY | XCB_EVENT_MASK_PROPERTY_CHANGE;
// In 32-bit units: as much as any property holds.
constexpr quint32 wholeProperty = 1 << 24;

// The root properties whose change the model follows.
std::array<xcb_atom_t, 6> rootProperties(const Atoms& atoms)
{
    return { atoms.clientList, atoms.clientListStacking, atoms.activeWindow, atoms.currentDesktop,
        atoms.desktopGeometry, atoms.desktopViewport };
}

xcb_get_property_cookie_t requestProperty(xcb_connection_t* c, quint32 window, xcb_atom_t atom)
{
    return xcb_get_property(c, false, window, atom, XCB_GET_PROPERTY_TYPE_ANY, 0, wholeProperty);
}

bool contains(std::span<const quint32> values, quint32 value)
{
    return std::ranges::find(values, value) != values.end();
}

quint32 first(const PropertyReply& reply, quint32 otherwise)
{
    const std::span<const quint32> all = values(reply);
    return all.empty() ? otherwise : all.front();
}

QString title(const PropertyReply& netName, const PropertyReply& name)
{
    if (const QByteArrayView text = bytes(netName); !text.isEmpty())
        return QString::fromUtf8(text);
    if (name && name->type == XCB_ATOM_STRING)
        return QString::fromLatin1(bytes(name));
    return QString::fromUtf8(bytes(name));
}

QString themeIconOf(const std::vector<DesktopEntry>& apps, const Client& client)
{
    for (const QString& name : iconNames(apps, client.instance, client.windowClass))
        if (!appIcon(name).isNull())
            return name;
    return { };
}

void selectEvents(xcb_connection_t* c, quint32 window, quint32 events)
{
    discard(c, xcb_change_window_attributes_checked(c, window, XCB_CW_EVENT_MASK, &events));
}

} // namespace

XWindowModel::XWindowModel(XConnection& x)
    : m_x(x)
    , m_screen(0, 0, x.screen().width_in_pixels, x.screen().height_in_pixels)
    , m_apps(readDesktopEntries(
          QStandardPaths::standardLocations(QStandardPaths::ApplicationsLocation)))
{
    m_update.setSingleShot(true);
    m_update.setInterval(gatherMs);
    connect(&m_update, &QTimer::timeout, this, &XWindowModel::update);
    m_hold.setSingleShot(true);
    m_hold.setInterval(holdMs);
    connect(&m_hold, &QTimer::timeout, this, [this] {
        qCInfo(traceX, "%.3f world held too long", traceClock());
        m_world = std::move(m_held);
        emit worldChanged();
    });
    connect(&x, &XConnection::received, this, &XWindowModel::handle);
    connect(&m_fvwm, &FvwmCommands::failed, this,
        [](const QByteArray& why) { qWarning("fvwm: %s", why.constData()); });
    const std::array<xcb_atom_t, 6> root = rootProperties(x.atoms());
    m_staleRoot.insert(root.begin(), root.end());
    update();
}

void XWindowModel::setThumbnail(quint32 window, const QImage& thumbnail)
{
    if (Client* client = find(window)) {
        client->thumbnail = thumbnail;
        schedule();
    }
}

// Focus and stacking come apart under click to focus, where a window can keep the focus while
// buried, and minimizing on focus alone would put away a window the click meant to raise.
void XWindowModel::toggle(quint32 window)
{
    const auto client = std::ranges::find(m_shown, window, &Client::window);
    if (client == m_shown.end())
        return;
    const auto shown = [this](quint32 w) {
        return std::ranges::find(m_shown, w, &Client::window) != m_shown.end();
    };
    const auto stacked = m_stacking | std::views::reverse;
    const auto top = std::ranges::find_if(stacked, shown);
    if (client->focused && !client->minimized && top != stacked.end() && *top == window)
        minimize(window);
    else
        activate(window);
}

void XWindowModel::handle(const xcb_generic_event_t* event)
{
    const Atoms& atoms = m_x.atoms();
    const quint32 root = m_x.screen().root;
    switch (event->response_type & ~0x80) {
    case XCB_CONFIGURE_NOTIFY: {
        const auto* configure = reinterpret_cast<const xcb_configure_notify_event_t*>(event);
        if (configure->window == root) {
            m_screen = QRect(0, 0, configure->width, configure->height);
            schedule();
            break;
        }
        Client* client = find(configure->window);
        if (!client)
            break;
        const bool synthetic = event->response_type & 0x80;
        qCInfo(traceX, "%.3f configure 0x%x %d,%d %s", traceClock(), configure->window,
            configure->x, configure->y, synthetic ? "synthetic" : "real");
        // ICCCM 4.1.5: a window manager tells a client it moved with a synthetic event, as fvwm
        // does each client of a page switch before it writes the viewport.
        if (synthetic)
            m_staleRoot.insert(atoms.desktopViewport);
        else
            m_unplaced.insert(client->window);
        schedule();
        break;
    }
    case XCB_REPARENT_NOTIFY: {
        const auto* reparent = reinterpret_cast<const xcb_reparent_notify_event_t*>(event);
        if (find(reparent->window)) {
            m_unplaced.insert(reparent->window);
            schedule();
        }
        break;
    }
    case XCB_PROPERTY_NOTIFY: {
        const auto* change = reinterpret_cast<const xcb_property_notify_event_t*>(event);
        if (change->window == root) {
            const std::array watched = rootProperties(atoms);
            if (std::ranges::find(watched, change->atom) != watched.end()) {
                qCInfo(traceX, "%.3f root property %u", traceClock(), change->atom);
                m_staleRoot.insert(change->atom);
                schedule();
            }
            break;
        }
        if (!find(change->window))
            break;
        for (Field field : { Field::Title, Field::Icon, Field::State, Field::Desktop }) {
            if (contains(atomsOf(field), change->atom)) {
                qCInfo(traceX, "%.3f property 0x%x %u", traceClock(), change->window, change->atom);
                m_stale.emplace(change->window, field);
                schedule();
            }
        }
        break;
    }
    }
}

void XWindowModel::schedule()
{
    if (!m_update.isActive())
        m_update.start();
}

// Every request goes out before any reply is waited for, so a pass costs one round trip, and
// one more if windows were added.
void XWindowModel::update()
{
    const double started = traceClock();
    // A place in the desktop is the root position plus the viewport, so both come from one read:
    // a page switch's events can still be queued when the viewport is read.
    if (m_staleRoot.contains(m_x.atoms().desktopViewport))
        for (const Client& client : m_clients)
            m_unplaced.insert(client.window);
    const std::vector<RootRequest> root = requestRoot();
    const std::vector<FieldRequest> fields = requestFields(m_stale);
    const std::vector<PlaceRequest> places = requestPlaces(m_unplaced);
    m_stale.clear();
    m_unplaced.clear();
    const std::vector<quint32> added = applyRoot(root);
    applyFields(fields);
    applyPlaces(places);
    add(added);
    const int roundTrips = !(root.empty() && fields.empty() && places.empty()) + !added.empty();

    std::vector<Client> shown;
    for (Client& client : m_clients) {
        client.focused = client.window == m_active;
        if (isShown(client, m_screen, m_desktop))
            shown.push_back(client);
    }
    World world;
    world.page = m_screen.size();
    world.grid = pageGrid(m_desktopSize, m_screen.size());
    world.viewport = m_viewport;
    world.windows = worldWindows(m_clients, m_stacking, m_desktop, m_viewport);
    const bool differs = shown != m_shown;
    qCInfo(traceX, "%.3f update in %.3f ms, %d round trips, %zu shown%s", traceClock(),
        traceClock() - started, roundTrips, shown.size(), differs ? ", changed" : "");
    if (differs) {
        m_shown = std::move(shown);
        emit changed();
    }
    offerWorld(std::move(world));
    for (quint32 window : added)
        if (const Client* client = find(window))
            emit appeared(*client);
}

// fvwm moves the windows of a page switch under a server grab, then writes the viewport after a
// round trip of its own, and under load an update can fall between.
void XWindowModel::offerWorld(World world)
{
    if (awaitsViewport(m_world, world)) {
        qCInfo(traceX, "%.3f world held", traceClock());
        m_held = std::move(world);
        if (!m_hold.isActive())
            m_hold.start();
        return;
    }
    m_hold.stop();
    if (world == m_world)
        return;
    qCInfo(traceX, "%.3f world changed", traceClock());
    m_world = std::move(world);
    emit worldChanged();
}

std::vector<XWindowModel::RootRequest> XWindowModel::requestRoot()
{
    std::vector<RootRequest> requests;
    for (xcb_atom_t atom : m_staleRoot)
        requests.push_back({ atom, requestProperty(m_x.xcb(), m_x.screen().root, atom) });
    m_staleRoot.clear();
    return requests;
}

// Returns the windows the client list gained.
std::vector<quint32> XWindowModel::applyRoot(const std::vector<RootRequest>& requests)
{
    const Atoms& atoms = m_x.atoms();
    std::vector<quint32> added;
    for (const RootRequest& request : requests) {
        const PropertyReply reply = take(m_x.xcb(), xcb_get_property_reply, request.cookie);
        if (request.atom == atoms.activeWindow) {
            m_active = first(reply, XCB_NONE);
        } else if (request.atom == atoms.currentDesktop) {
            m_desktop = first(reply, 0);
        } else if (request.atom == atoms.desktopGeometry) {
            const std::span<const quint32> size = values(reply);
            m_desktopSize = size.size() < 2 ? QSize() : QSize(int(size[0]), int(size[1]));
        } else if (request.atom == atoms.desktopViewport) {
            // Empty until the first change of page.
            const std::span<const quint32> at = values(reply);
            m_viewport = at.size() < 2 ? QPoint() : QPoint(int(at[0]), int(at[1]));
        } else if (request.atom == atoms.clientListStacking) {
            const std::span<const quint32> stacking = values(reply);
            m_stacking.assign(stacking.begin(), stacking.end());
        } else if (request.atom == atoms.clientList) {
            std::vector<Client> clients;
            for (quint32 window : values(reply)) {
                if (Client* client = find(window)) {
                    clients.push_back(std::move(*client));
                } else if (!m_x.owns(window)) {
                    // Selecting events on one of the panel's windows would replace Qt's mask.
                    clients.emplace_back().window = window;
                    added.push_back(window);
                }
            }
            m_clients = std::move(clients);
        }
    }
    return added;
}

std::vector<XWindowModel::FieldRequest> XWindowModel::requestFields(
    const std::set<std::pair<quint32, Field>>& fields)
{
    std::vector<FieldRequest> requests;
    for (const auto& [window, field] : fields) {
        FieldRequest& request = requests.emplace_back(window, field);
        const std::array<xcb_atom_t, 2> atoms = atomsOf(field);
        for (std::size_t i = 0; i < atoms.size(); ++i)
            if (atoms[i] != XCB_ATOM_NONE)
                request.cookies[i] = requestProperty(m_x.xcb(), window, atoms[i]);
    }
    return requests;
}

void XWindowModel::applyFields(const std::vector<FieldRequest>& requests)
{
    const Atoms& atoms = m_x.atoms();
    for (const FieldRequest& request : requests) {
        const PropertyReply reply = take(m_x.xcb(), xcb_get_property_reply, request.cookies[0]);
        PropertyReply second;
        if (atomsOf(request.field)[1] != XCB_ATOM_NONE)
            second = take(m_x.xcb(), xcb_get_property_reply, request.cookies[1]);
        Client* client = find(request.window);
        if (!client)
            continue;
        switch (request.field) {
        case Field::Title:
            client->title = title(reply, second);
            break;
        case Field::Icon: {
            // The instance and then the class, each ending in a NUL.
            const QList<QByteArray> names = bytes(second).toByteArray().split('\0');
            client->instance = QString::fromLatin1(names.value(0));
            client->windowClass = QString::fromLatin1(names.value(1));
            client->icons = decodeIcons(values(reply));
            client->themeIcon = themeIconOf(m_apps, *client);
            break;
        }
        case Field::State: {
            const std::span<const quint32> state = values(reply);
            const auto has = [state](xcb_atom_t atom) { return contains(state, atom); };
            if (has(atoms.stateHidden) && !client->minimized)
                client->minimizedOrder = ++m_minimizations;
            client->minimized = has(atoms.stateHidden);
            client->maximized = has(atoms.stateMaximizedVert) && has(atoms.stateMaximizedHorz);
            client->pinned = has(atoms.stateSticky);
            client->skipTaskbar = has(atoms.stateSkipTaskbar);
            break;
        }
        case Field::Desktop:
            client->desktop = first(reply, allDesktops);
            break;
        }
    }
}

std::vector<XWindowModel::PlaceRequest> XWindowModel::requestPlaces(
    const std::set<quint32>& windows)
{
    std::vector<PlaceRequest> requests;
    for (quint32 window : windows)
        requests.push_back({ window, xcb_get_geometry(m_x.xcb(), window),
            xcb_translate_coordinates(m_x.xcb(), window, m_x.screen().root, 0, 0) });
    return requests;
}

void XWindowModel::applyPlaces(const std::vector<PlaceRequest>& requests)
{
    for (const PlaceRequest& request : requests) {
        const auto size = take(m_x.xcb(), xcb_get_geometry_reply, request.size);
        const auto origin = take(m_x.xcb(), xcb_translate_coordinates_reply, request.origin);
        const auto client = std::ranges::find(m_clients, request.window, &Client::window);
        if (client == m_clients.end())
            continue;
        if (!size || !origin) {
            m_clients.erase(client);
            continue;
        }
        const int border = 2 * size->border_width;
        client->geometry = QRect(origin->dst_x - size->border_width,
            origin->dst_y - size->border_width, size->width + border, size->height + border);
    }
}

// Events are selected before anything is read, so no change falls between.
void XWindowModel::add(const std::vector<quint32>& windows)
{
    std::set<std::pair<quint32, Field>> fields;
    for (quint32 window : windows) {
        selectEvents(m_x.xcb(), window, clientEvents);
        for (Field field : { Field::Title, Field::Icon, Field::State, Field::Desktop })
            fields.emplace(window, field);
    }
    const std::vector<FieldRequest> fieldRequests = requestFields(fields);
    const std::vector<PlaceRequest> placeRequests
        = requestPlaces({ windows.begin(), windows.end() });
    applyFields(fieldRequests);
    applyPlaces(placeRequests);
}

std::array<xcb_atom_t, 2> XWindowModel::atomsOf(Field field) const
{
    const Atoms& atoms = m_x.atoms();
    switch (field) {
    case Field::Title:
        return { atoms.wmName, XCB_ATOM_WM_NAME };
    case Field::Icon:
        return { atoms.wmIcon, XCB_ATOM_WM_CLASS };
    case Field::State:
        return { atoms.wmState, XCB_ATOM_NONE };
    case Field::Desktop:
        return { atoms.wmDesktop, XCB_ATOM_NONE };
    }
    return { };
}

Client* XWindowModel::find(quint32 window)
{
    const auto client = std::ranges::find(m_clients, window, &Client::window);
    return client == m_clients.end() ? nullptr : &*client;
}
