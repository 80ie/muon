#include "panel/group.h"
#include "panel/config.h"
#include "panel/popout.h"

#include <utility>

Group::Group(const Palette& palette, const Catalog& catalog, const Config& config,
    Lineup::Create create, std::map<QString, QPoint>& windowPositions, QWidget* parent)
    : ShelfWidget(parent)
    , m_lineup(palette, catalog, config, std::move(create), windowPositions, this)
{
    connect(&m_lineup, &Lineup::lengthChanged, this, &ShelfWidget::lengthChanged);
    connect(this, &ShelfWidget::sideChanged, &m_lineup, &Lineup::setSide);
    connect(this, &ShelfWidget::workspaceFontChanged, &m_lineup, &Lineup::setWorkspaceFont);
}

QString Group::id() const { return groupType.toString(); }

void Group::resizeEvent(QResizeEvent*) { m_lineup.setGeometry(rect()); }

Lineup* Group::lineupOf(ShelfWidget* item)
{
    auto* group = qobject_cast<Group*>(item);
    return group ? &group->m_lineup : nullptr;
}

QStringList Lineup::keys() const
{
    QStringList ids;
    for (const Slot& slot : m_slots) {
        ids.append(slot.id);
        if (const Lineup* inner = Group::lineupOf(slot.widget))
            ids.append(inner->keys());
    }
    return ids;
}

QStringList Lineup::poppedOut() const
{
    QStringList ids;
    for (const Slot& slot : m_slots) {
        if (slot.window)
            ids.append(slot.id);
        if (const Lineup* inner = Group::lineupOf(slot.widget))
            ids.append(inner->poppedOut());
    }
    return ids;
}

std::map<QString, QStringList> Lineup::groups() const
{
    std::map<QString, QStringList> groups;
    for (const Slot& slot : m_slots) {
        if (const Lineup* inner = Group::lineupOf(slot.widget)) {
            groups[slot.id] = inner->order();
            groups.merge(inner->groups());
        }
    }
    return groups;
}

Lineup& Lineup::holder(const QString& id)
{
    return const_cast<Lineup&>(std::as_const(*this).holder(id));
}

const Lineup& Lineup::holder(const QString& id) const
{
    const Lineup* found = holding(id);
    return found ? *found : *this;
}

// A group of the items the config lists for it, laid out as here but with no room at its ends.
ShelfWidget* Lineup::makeGroup(const QString& id)
{
    auto* group = new Group(m_palette, m_catalog, m_config, m_create, m_windowPositions, this);
    Lineup& inner = group->lineup();
    inner.m_side = m_side;
    inner.m_spacing = m_spacing;
    inner.m_endRoom = false;
    inner.m_workspaceFont = m_workspaceFont;
    for (const QString& key : m_config.groupItems(id))
        inner.m_slots.push_back(inner.make(key));
    connect(&inner, &Lineup::arranged, this, &Lineup::arranged);
    connect(&inner, &Lineup::widgetsChanged, this, &Lineup::widgetsChanged);
    connect(&inner, &Lineup::paddingChanged, this, &Lineup::paddingChanged);
    connect(&inner, &Lineup::collapsedChanged, this, &Lineup::collapsedChanged);
    connect(&inner, &Lineup::menuRequested, this, &Lineup::menuRequested);
    return group;
}

const Lineup* Lineup::holding(const QString& id) const
{
    for (const Slot& slot : m_slots) {
        if (slot.id == id)
            return this;
        if (const Lineup* inner = Group::lineupOf(slot.widget))
            if (const Lineup* found = inner->holding(id))
                return found;
    }
    return nullptr;
}

void Lineup::liftAll(const QStringList& ids)
{
    for (Slot& slot : m_slots) {
        if (slot.docked() && ids.contains(slot.id))
            lift(slot);
        if (Lineup* inner = Group::lineupOf(slot.widget))
            inner->liftAll(ids);
    }
}
