#include "panel/shelves.h"
#include "panel/configtoml.h"
#include "sdk/itemplugin.h"
#include "widgets/catalog.h"
#include "widgets/itemstore.h"
#include "widgets/shelfwidget.h"

#include <QGuiApplication>
#include <QScreen>
#include <QSignalBlocker>

#include <algorithm>
#include <utility>

Shelves::Shelves(const Palette& palette, const Catalog& catalog, const Config& config,
    QString configPath, QStringList offered, Services& services, Create create)
    : m_palette(palette)
    , m_catalog(catalog)
    , m_configPath(std::move(configPath))
    , m_offered(std::move(offered))
    , m_services(services)
    , m_create(std::move(create))
{
    connect(qGuiApp, &QGuiApplication::primaryScreenChanged, this, &Shelves::follow);
    follow(QGuiApplication::primaryScreen());
    load(config);
}

void Shelves::save()
{
    saveConfig(m_config, m_configPath);
    emit changed();
}

void Shelves::load(const Config& config)
{
    const Config before = m_config;
    m_config = config;
    for (const auto& [edge, panel] : m_panels) {
        const auto shelf = m_config.shelves.find(edge);
        if (shelf == m_config.shelves.end())
            continue;
        setUp(*panel, edge);
        // Else it stays as the user has it for the session.
        if (shelf->second.autoHide != before.shelves.at(edge).autoHide)
            panel->setAutoHide(shelf->second.autoHide);
    }
    matchPanels();
    emit loaded();
}

bool Shelves::add(Qt::Edge edge)
{
    if (!m_config.shelves.try_emplace(edge).second)
        return false;
    matchPanels();
    save();
    return true;
}

bool Shelves::remove(Qt::Edge edge)
{
    if (m_config.shelves.size() < 2 || !m_config.shelves.erase(edge))
        return false;
    matchPanels();
    keepArrangement();
    return true;
}

bool Shelves::moveItem(const QString& key, Qt::Edge to, const QString& before)
{
    Panel* target = panel(to);
    const auto held = std::ranges::find_if(
        m_panels, [&key](const auto& shelf) { return shelf.second->order().contains(key); });
    const QString type = m_config.typeOf(key);
    if (!target || held == m_panels.end() || held->first == to || !m_offered.contains(type)
        || !m_catalog.fits(type, shelfKind(to)))
        return false;
    Panel& source = *held->second;
    const QStringList moved = m_config.withGroupItems({ key });
    QStringList windows = source.poppedOut();
    windows.removeIf([&moved](const QString& id) { return !moved.contains(id); });
    {
        // Else keepArrangement would clear the items of a group that no panel holds.
        const QSignalBlocker blocker(source);
        source.remove(key);
    }
    target->put(key, before);
    for (const QString& id : std::as_const(windows))
        target->popOut(id);
    return true;
}

void Shelves::matchPanels()
{
    // Kept until the listeners of shelvesChanged have let go of them.
    std::vector<std::unique_ptr<Panel>> gone;
    for (auto it = m_panels.begin(); it != m_panels.end();) {
        if (m_config.shelves.contains(it->first)) {
            ++it;
        } else {
            gone.push_back(std::move(it->second));
            it = m_panels.erase(it);
        }
    }
    bool made = false;
    for (const auto& [edge, shelf] : m_config.shelves) {
        std::unique_ptr<Panel>& panel = m_panels[edge];
        if (panel)
            continue;
        panel = makePanel();
        setUp(*panel, edge);
        panel->setAutoHide(shelf.autoHide);
        if (m_shown)
            panel->show();
        made = true;
    }
    joinShelves();
    if (made || !gone.empty())
        emit shelvesChanged();
}

void Shelves::setUp(Panel& panel, Qt::Edge edge)
{
    const ShelfConfig& shelf = m_config.shelves.at(edge);
    panel.setSide(edge);
    panel.setThickness(shelf.thickness(edge));
    panel.setSpacing(shelf.spacing);
    panel.setStandardIncrements(shelf.standardIncrements);
    panel.setWorkspaceFont(m_config.font);
    panel.arrange(shelf.items, m_config.poppedOut);
}

std::unique_ptr<Panel> Shelves::makePanel()
{
    auto panel = std::make_unique<Panel>(m_palette, m_catalog, m_config,
        [this](const QString& id, QWidget* parent) { return makeItem(id, parent); });
    Panel* p = panel.get();
    connect(p, &Panel::thicknessChanged, this, &Shelves::joinShelves);
    connect(p, &Panel::thicknessDragged, this, [this, p](int thickness) {
        m_config.shelves[p->side()].setThickness(p->side(), thickness);
        save();
    });
    connect(p, &Panel::arranged, this, &Shelves::keepArrangement);
    connect(p, &Panel::collapsedChanged, this, [this](const QString& id, bool shut) {
        m_config.setCollapsed(id, shut);
        save();
    });
    connect(p, &Panel::settingsRequested, this,
        [this, p](const QString& id) { emit settingsRequested(p->side(), id); });
    connect(p, &Panel::quitRequested, this, &Shelves::quitRequested);
    return panel;
}

void Shelves::follow(QScreen* screen)
{
    connect(screen, &QScreen::geometryChanged, this, &Shelves::joinShelves, Qt::UniqueConnection);
    joinShelves();
}

void Shelves::joinShelves()
{
    const auto thickness = [this](Qt::Edge edge) {
        const Panel* shelf = panel(edge);
        return shelf ? shelf->thickness() : 0;
    };
    const QMargins shelves(thickness(Qt::LeftEdge), thickness(Qt::TopEdge),
        thickness(Qt::RightEdge), thickness(Qt::BottomEdge));
    for (const auto& [edge, panel] : m_panels)
        panel->setShelves(shelves, m_config.corners);
}

void Shelves::setCorners(Qt::Orientation corners)
{
    m_config.corners = corners;
    joinShelves();
}

// The store goes with the item.
ShelfWidget* Shelves::makeItem(const QString& id, QWidget* parent)
{
    auto store = std::make_unique<ItemStore>(id, m_config.settings(id));
    connect(store.get(), &ItemStore::changed, this, [this, id, &kept = *store] {
        m_config.setSettings(id, kept.values());
        save();
    });
    ShelfWidget* widget
        = m_create(m_config.typeOf(id), { m_palette, store.get(), m_services, parent });
    if (widget)
        store.release()->setParent(widget);
    return widget;
}

void Shelves::keepArrangement()
{
    std::map<QString, QStringList> groups;
    m_config.poppedOut.clear();
    for (const auto& [edge, panel] : m_panels) {
        m_config.shelves[edge].items = panel->order();
        groups.merge(panel->groups());
        m_config.poppedOut += panel->poppedOut();
    }
    m_config.setGroups(groups);
    save();
}

void Shelves::show()
{
    m_shown = true;
    for (const auto& [edge, panel] : m_panels)
        panel->show();
}

std::vector<Panel*> Shelves::panels() const
{
    std::vector<Panel*> all;
    for (const auto& [edge, panel] : m_panels)
        all.push_back(panel.get());
    return all;
}

Panel* Shelves::panel(Qt::Edge edge) const
{
    const auto found = m_panels.find(edge);
    return found == m_panels.end() ? nullptr : found->second.get();
}

ShelfConfig* Shelves::configOf(const Panel* panel)
{
    for (auto& [edge, shelf] : m_config.shelves)
        if (panel && this->panel(edge) == panel)
            return &shelf;
    return nullptr;
}

bool Shelves::move(Qt::Edge from, Qt::Edge to)
{
    if (!m_panels.contains(from) || m_panels.contains(to))
        return false;
    auto shelf = m_config.shelves.extract(from);
    shelf.key() = to;
    m_config.shelves.insert(std::move(shelf));
    auto panel = m_panels.extract(from);
    panel.key() = to;
    m_panels.insert(std::move(panel));
    m_panels.at(to)->setSide(to);
    m_panels.at(to)->setThickness(m_config.shelves.at(to).thickness(to));
    joinShelves();
    emit shelvesChanged();
    return true;
}

QStringList Shelves::fitting(Qt::Edge edge) const
{
    QStringList placed;
    for (const QString& key : m_config.placed())
        placed.append(m_config.typeOf(key));
    return m_catalog.fitting(shelfKind(edge), m_offered, placed);
}

void Shelves::setOffered(QStringList offered)
{
    m_offered = std::move(offered);
    for (const auto& [edge, panel] : m_panels)
        panel->makeMissing();
}

void Shelves::setWorkspaceFont(const paint::FontChoice& font)
{
    for (const auto& [edge, panel] : m_panels)
        panel->setWorkspaceFont(font);
}

void Shelves::paletteChanged()
{
    for (const auto& [edge, panel] : m_panels)
        panel->paletteChanged();
}
