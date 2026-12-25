// The calls of Lineup that make its items' widgets and remove them.
#include "panel/config.h"
#include "panel/group.h"
#include "panel/lineup.h"
#include "panel/popout.h"
#include "widgets/catalog.h"
#include "widgets/shelfwidget.h"

#include <utility>

using namespace Qt::StringLiterals;

// A slot for `id`, holding a new widget unless the widget cannot run here or does not fit.
Lineup::Slot Lineup::make(const QString& id)
{
    Slot slot;
    slot.id = id;
    if (m_config.typeOf(id) != u"separator"_s)
        slot.padding = m_config.padding(id);
    slot.titlebar = m_config.titlebar(id);
    slot.collapsed = slot.titlebar && m_config.collapsed(id);
    if (m_catalog.fits(m_config.typeOf(id), shelfKind(m_side)))
        slot.widget = m_config.typeOf(id) == groupType ? makeGroup(id) : m_create(id, this);
    if (slot.widget) {
        connect(slot.widget, &ShelfWidget::lengthChanged, this, &Lineup::reflow);
        slot.widget->setSide(m_side);
        slot.widget->setWorkspaceFont(m_workspaceFont);
        slot.widget->show();
    }
    return slot;
}

void Lineup::makeMissing()
{
    bool made = false;
    for (Slot& slot : m_slots) {
        if (!slot.widget) {
            slot = make(slot.id);
            made = made || slot.widget;
        } else if (Lineup* inner = Group::lineupOf(slot.widget)) {
            inner->makeMissing();
        }
    }
    if (!made)
        return;
    reflow();
    emit widgetsChanged();
}

void Lineup::dropUnfit()
{
    bool dropped = false;
    for (Slot& slot : m_slots) {
        if (!slot.widget || m_catalog.fits(m_config.typeOf(slot.id), shelfKind(m_side)))
            continue;
        if (slot.window)
            m_windowPositions[slot.id] = slot.window->pos();
        // A window takes its widget with it.
        if (!std::exchange(slot.window, nullptr))
            delete slot.widget;
        slot.widget = nullptr;
        dropped = true;
    }
    if (dropped)
        emit widgetsChanged();
}
