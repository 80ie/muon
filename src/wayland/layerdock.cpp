#include "wayland/layerdock.h"
#include "paint/side.h"

#include <LayerShellQt/Window>

#include <QGuiApplication>
#include <QMargins>
#include <QScreen>
#include <QWidget>

using namespace Qt::StringLiterals;
using Surface = LayerShellQt::Window;

namespace {

Surface* layerSurface(QWidget& widget)
{
    widget.winId();
    Surface* surface = Surface::get(widget.windowHandle());
    surface->setScope(u"muon"_s);
    surface->setKeyboardInteractivity(Surface::KeyboardInteractivityNone);
    // An output that goes dismisses its surfaces, and the panel is to come back on another.
    surface->setCloseOnDismissed(false);
    return surface;
}

Surface::Anchor anchor(Qt::Edge side)
{
    switch (side) {
    case Qt::TopEdge:
        return Surface::AnchorTop;
    case Qt::BottomEdge:
        return Surface::AnchorBottom;
    case Qt::LeftEdge:
        return Surface::AnchorLeft;
    case Qt::RightEdge:
        return Surface::AnchorRight;
    }
    Q_UNREACHABLE_RETURN(Surface::AnchorTop);
}

} // namespace

// A surface that keeps room for itself is laid beside those made before it, so two at a corner
// would lie by their age. The panel keeps none and goes by its margins.
LayerDock::LayerDock(QWidget& panel)
    : m_panel(panel)
{
    if (QGuiApplication::platformName() != u"wayland")
        return;
    m_surface = layerSurface(panel);
    m_surface->setAnchors({ Surface::AnchorTop, Surface::AnchorLeft });
    m_surface->setExclusiveZone(-1);
    m_room = std::make_unique<QWidget>(
        nullptr, Qt::FramelessWindowHint | Qt::WindowTransparentForInput);
    m_room->setAttribute(Qt::WA_TranslucentBackground);
    m_room->resize(1, 1);
    layerSurface(*m_room)->setDesiredSize(m_room->size());
}

LayerDock::~LayerDock() = default;

void LayerDock::place(Qt::Edge side, const QRect& panel, int room, QScreen* screen)
{
    if (!m_surface)
        return;
    const QPoint at = panel.topLeft() - screen->geometry().topLeft();
    m_surface->setMargins(QMargins(at.x(), at.y(), 0, 0));
    m_surface->setDesiredSize(panel.size());
    const int thickness = isHorizontal(side) ? panel.height() : panel.width();
    m_surface->setLayer(thickness > room ? Surface::LayerOverlay : Surface::LayerTop);
    Surface* keeper = Surface::get(m_room->windowHandle());
    keeper->setAnchors(anchor(side));
    keeper->setExclusiveZone(room);
    // The compositor takes these with the surface's next frame, which nothing else would draw.
    m_room->update();
    if (m_screen != screen)
        moveTo(screen);
}

// A layer surface stays with the output it was made on, even one that is gone.
void LayerDock::moveTo(QScreen* screen)
{
    m_screen = screen;
    for (QWidget* widget : { &m_panel, m_room.get() }) {
        Surface::get(widget->windowHandle())->setScreen(screen);
        if (widget->isVisible()) {
            widget->hide();
            widget->show();
        }
    }
    m_room->show();
}
