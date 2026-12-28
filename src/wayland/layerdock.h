#pragma once

#include <QPointer>
#include <QRect>
#include <qnamespace.h>

#include <memory>

class QScreen;
class QWidget;

namespace LayerShellQt {
class Window;
}

// A panel as a layer surface, and an empty one that keeps its room. Off Wayland it does nothing.
class LayerDock {
public:
    // Before `panel` is first shown.
    explicit LayerDock(QWidget& panel);
    ~LayerDock();

    bool active() const { return m_surface; }
    // Lays the panel at `panel` on `screen`, and keeps `room` along its edge `side`. A panel past
    // its room lies over all else, the other shelves too.
    void place(Qt::Edge side, const QRect& panel, int room, QScreen* screen);

private:
    void moveTo(QScreen* screen);

    QWidget& m_panel;
    LayerShellQt::Window* m_surface = nullptr;
    std::unique_ptr<QWidget> m_room;
    QPointer<QScreen> m_screen;
};
