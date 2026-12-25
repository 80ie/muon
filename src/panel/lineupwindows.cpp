// The calls of Lineup that move items between their slots and windows of their own.
#include "panel/lineup.h"
#include "panel/popout.h"
#include "widgets/shelfwidget.h"

#include <QScreen>

#include <algorithm>

namespace {

// Between the panel and a widget's window the first time it pops out.
constexpr int windowGap = 8;
// The widest window that opens for an item from a row, as wide as a new side shelf.
constexpr int sideShelfWidth = 160;

} // namespace

void Lineup::popOut(const QString& id)
{
    if (Slot* slot = find(id); slot && slot->docked()) {
        lift(*slot);
        emit arranged();
    }
}

void Lineup::dock(const QString& id)
{
    if (Slot* slot = find(id); slot && slot->window)
        dock(*slot);
}

// Beside the panel on the desktop's side, level with the slot as far as the screen allows.
QPoint Lineup::windowPlace(const QRect& docked, QSize size) const
{
    const QRect panel = turned(window()->geometry());
    const QRect bounds = turned(screen()->geometry());
    const QSize turnedSize = turned(QRect(QPoint(), size)).size();
    const bool before = m_side == Qt::LeftEdge || m_side == Qt::TopEdge;
    const int x
        = before ? panel.right() + 1 + windowGap : panel.left() - windowGap - turnedSize.width();
    const int y
        = std::clamp(turned(docked).y(), bounds.top(), bounds.bottom() + 1 - turnedSize.height());
    return turned(QRect(x, y, 0, 0)).topLeft();
}

QRect Lineup::desktopSide() const
{
    const QRect panel = window()->geometry();
    QRect side = screen()->geometry();
    switch (m_side) {
    case Qt::LeftEdge:
        side.setLeft(panel.right() + 1 + windowGap);
        break;
    case Qt::RightEdge:
        side.setRight(panel.left() - 1 - windowGap);
        break;
    case Qt::TopEdge:
        side.setTop(panel.bottom() + 1 + windowGap);
        break;
    case Qt::BottomEdge:
        side.setBottom(panel.top() - 1 - windowGap);
        break;
    }
    return side;
}

void Lineup::lift(Slot& slot)
{
    const QRect docked(slot.widget->mapToGlobal(QPoint(0, 0)), slot.widget->size());
    const int width
        = isHorizontal(m_side) ? std::min(docked.width(), sideShelfWidth) : docked.width();
    slot.widget->setSide(windowSide());
    slot.window = std::make_unique<PopOut>(*slot.widget, name(slot.id), width, m_palette);
    PopOut& window = *slot.window;
    const QString id = slot.id;
    // Queued, so that the window is not deleted inside its own close event.
    connect(&window, &PopOut::closing, this, [this, id] { dock(id); }, Qt::QueuedConnection);
    connect(&window, &PopOut::settled, this, [this, id](QPoint at) {
        m_windowPositions[id] = at;
        emit arranged();
    });
    connect(&window, &PopOut::menuRequested, this,
        [this, id](QPoint at, QPoint global) { emit menuRequested(id, at, global); });
    // The place is the frame's, as pos() reads it back. Qt takes it so only for a window it has
    // yet to make; one made already goes by its inside, which fvwm put 11 pixels low.
    const auto remembered = m_windowPositions.find(id);
    if (remembered == m_windowPositions.end())
        window.keepWithin(desktopSide());
    window.move(remembered != m_windowPositions.end() ? remembered->second
                                                      : windowPlace(docked, window.size()));
    window.show();
    reflow();
}

void Lineup::dock(Slot& slot)
{
    m_windowPositions[slot.id] = slot.window->pos();
    slot.widget->setParent(this);
    slot.widget->setSide(m_side);
    slot.widget->show();
    slot.window.reset();
    reflow();
    emit arranged();
}
