// The calls of Lineup that move items between their slots and windows of their own.
#include "panel/lineup.h"
#include "panel/popout.h"
#include "widgets/shelfwidget.h"

#include <QScreen>

#include <algorithm>

namespace {

// Between the panel and a widget's window the first time it pops out.
constexpr int windowGap = 8;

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

// The first time, the window opens beside the panel, level with the slot as far as the screen
// allows.
void Lineup::lift(Slot& slot)
{
    const QRect panel = window()->geometry();
    const QRect docked(slot.widget->mapToGlobal(QPoint(0, 0)), slot.widget->size());
    slot.window = std::make_unique<PopOut>(*slot.widget, name(slot.id), docked.width(), m_palette);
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
    QPoint at = docked.topLeft();
    if (const auto remembered = m_windowPositions.find(id); remembered != m_windowPositions.end()) {
        at = remembered->second;
    } else {
        const QRect bounds = screen()->geometry();
        at.setX(m_side == Qt::LeftEdge ? panel.right() + 1 + windowGap
                                       : panel.left() - windowGap - window.width());
        at.setY(std::clamp(at.y(), bounds.top(), bounds.bottom() + 1 - window.height()));
    }
    window.move(at);
    window.show();
    reflow();
}

void Lineup::dock(Slot& slot)
{
    m_windowPositions[slot.id] = slot.window->pos();
    slot.widget->setParent(this);
    slot.widget->show();
    slot.window.reset();
    reflow();
    emit arranged();
}
