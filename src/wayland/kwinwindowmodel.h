#pragma once

#include "windows/appicons.h"
#include "windows/windowmodel.h"

#include <QTimer>

#include <map>
#include <memory>
#include <vector>

namespace KWayland::Client {
class PlasmaVirtualDesktop;
class PlasmaVirtualDesktopManagement;
class PlasmaWindow;
class PlasmaWindowManagement;
}

// KWin's windows, with its virtual desktops for the pages.
class KWinWindowModel : public WindowModel {
    Q_OBJECT

public:
    // Null where the compositor is not KWin, or does not let us have its windows.
    static std::unique_ptr<KWinWindowModel> open();
    KWinWindowModel(std::unique_ptr<KWayland::Client::PlasmaWindowManagement> windows,
        std::unique_ptr<KWayland::Client::PlasmaVirtualDesktopManagement> desktops);
    ~KWinWindowModel() override;

    const std::vector<Client>& clients() const override { return m_clients; }
    const std::vector<Client>& shown() const override { return m_shown; }
    const World& world() const override { return m_world; }

    void toggle(quint32 window) override;
    void activate(quint32 window) override;
    void minimize(quint32 window) override;
    void close(quint32 window) override;
    void setMaximized(quint32 window, bool maximized) override;
    void setPinned(quint32 window, bool pinned) override;
    void showPage(QPoint page) override;
    void focus(quint32 window) override;
    // KWin takes no place for a window, so one goes to the page it was dropped on and lies there
    // as it did before.
    void moveBy(quint32 window, QPoint by) override;
    void carry(quint32 window) override;

private:
    void add(KWayland::Client::PlasmaWindow* window);
    void remove(quint32 id);
    void readIcon(quint32 id);
    void read(Client& client);
    void schedule();
    void update();
    World worldOf(QSize page) const;
    std::vector<quint32> stacking() const;
    int currentDesktop() const;
    // The desktop at `page`, null past the last.
    KWayland::Client::PlasmaVirtualDesktop* desktopAt(QPoint page) const;
    Client* find(quint32 id);

    std::unique_ptr<KWayland::Client::PlasmaWindowManagement> m_management;
    std::unique_ptr<KWayland::Client::PlasmaVirtualDesktopManagement> m_desktops;
    // By the ids the clients have, which are ours: KWin's are not numbers.
    std::map<quint32, KWayland::Client::PlasmaWindow*> m_windows;
    quint32 m_lastId = 0;
    std::vector<Client> m_clients;
    std::vector<Client> m_shown;
    std::vector<DesktopEntry> m_apps;
    World m_world;
    quint64 m_minimizations = 0;
    QTimer m_update;
};
