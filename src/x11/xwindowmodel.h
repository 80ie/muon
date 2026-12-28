#pragma once

#include "windows/appicons.h"
#include "windows/windowmodel.h"
#include "x11/fvwm.h"

#include <QTimer>

#include <array>
#include <set>
#include <utility>
#include <vector>

#include <xcb/xcb.h>

class XConnection;

// The client windows an X window manager lists. Each is read once when it appears and then
// changed only by the events that report a change. The pages are fvwm's to change.
class XWindowModel : public WindowModel {
    Q_OBJECT

public:
    explicit XWindowModel(XConnection& x);

    XConnection& connection() const { return m_x; }
    const std::vector<Client>& clients() const override { return m_clients; }
    const std::vector<Client>& shown() const override { return m_shown; }
    const World& world() const override { return m_world; }
    void setThumbnail(quint32 window, const QImage& thumbnail);

    void toggle(quint32 window) override;
    void activate(quint32 window) override;
    void minimize(quint32 window) override;
    void close(quint32 window) override;
    void setMaximized(quint32 window, bool maximized) override;
    void setPinned(quint32 window, bool pinned) override;
    void showPage(QPoint page) override;
    void focus(quint32 window) override;
    void moveBy(quint32 window, QPoint by) override;
    void carry(quint32 window) override;

signals:
    // Once for each window that joins the client list, shown or not, with its fields read.
    void appeared(const Client& client);

private:
    enum class Field { Title, Icon, State, Desktop };
    struct RootRequest {
        xcb_atom_t atom;
        xcb_get_property_cookie_t cookie;
    };
    struct FieldRequest {
        quint32 window;
        Field field;
        std::array<xcb_get_property_cookie_t, 2> cookies;
    };
    struct PlaceRequest {
        quint32 window;
        xcb_get_geometry_cookie_t size;
        xcb_translate_coordinates_cookie_t origin;
    };

    void handle(const xcb_generic_event_t* event);
    void schedule();
    void update();
    void offerWorld(World world);
    std::vector<RootRequest> requestRoot();
    std::vector<quint32> applyRoot(const std::vector<RootRequest>& requests);
    std::vector<FieldRequest> requestFields(const std::set<std::pair<quint32, Field>>& fields);
    void applyFields(const std::vector<FieldRequest>& requests);
    std::vector<PlaceRequest> requestPlaces(const std::set<quint32>& windows);
    void applyPlaces(const std::vector<PlaceRequest>& requests);
    void add(const std::vector<quint32>& windows);
    std::array<xcb_atom_t, 2> atomsOf(Field field) const;
    Client* find(quint32 window);

    XConnection& m_x;
    FvwmCommands m_fvwm;
    QRect m_screen;
    quint32 m_desktop = 0;
    QSize m_desktopSize;
    QPoint m_viewport;
    quint32 m_active = 0;
    std::vector<quint32> m_stacking;
    std::vector<Client> m_clients;
    std::vector<Client> m_shown;
    std::vector<DesktopEntry> m_apps;
    World m_world;
    // A world that awaits its viewport, shown when the hold runs out.
    World m_held;
    QTimer m_hold;
    quint64 m_minimizations = 0;
    std::set<xcb_atom_t> m_staleRoot;
    std::set<std::pair<quint32, Field>> m_stale;
    std::set<quint32> m_unplaced;
    QTimer m_update;
};
