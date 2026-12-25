#include "settings/shelfnodes.h"
#include "palette/palette.h"
#include "panel/shelves.h"
#include "settings/itemheader.h"
#include "settings/itempage.h"
#include "settings/newitempage.h"
#include "settings/paletteeditor.h"
#include "settings/shelfpage.h"
#include "settings/shelftree.h"
#include "widgets/catalog.h"
#include "widgets/shelfwidget.h"

#include <QIcon>
#include <QSignalBlocker>
#include <QStackedWidget>
#include <QTreeWidget>

#include <algorithm>
#include <iterator>
#include <utility>

using namespace Qt::StringLiterals;

namespace {

constexpr int keyRole = Qt::UserRole;
// In the config's order.
constexpr Qt::Edge edges[] { Qt::TopEdge, Qt::LeftEdge, Qt::RightEdge, Qt::BottomEdge };
constexpr QLatin1StringView shelfIcon = ":/icons/settings/tree/tree_shelf.png"_L1;
constexpr QLatin1StringView newItemIcon = ":/icons/settings/tree/new_item.png"_L1;
constexpr QLatin1StringView warningIcon = ":/icons/settings/tree/warning.png"_L1;
constexpr QLatin1StringView newItemLarge = ":/icons/settings/big/plugin.png"_L1;

QString keyOf(const QTreeWidgetItem* node) { return node->data(0, keyRole).toString(); }

// Deleted later, since a page can be the one whose button asked for this.
void removeNode(QTreeWidgetItem* node)
{
    pageOf(node)->deleteLater();
    delete node;
}

} // namespace

ShelfNodes::ShelfNodes(Shelves& shelves, PaletteEditor& palette, Catalog& catalog,
    const Services& services, QTreeWidgetItem& workspace, QStackedWidget& stack, QObject* parent)
    : QObject(parent)
    , m_shelves(shelves)
    , m_palette(palette)
    , m_catalog(catalog)
    , m_services(services)
    , m_workspace(workspace)
    , m_tree(workspace.treeWidget())
    , m_stack(stack)
{
    // A drop takes the node out of its shelf and puts it in again. Only items under a shelf have
    // keys, and fill gives a node its key once it is in.
    connect(m_tree->model(), &QAbstractItemModel::rowsInserted, this,
        [this](const QModelIndex& parent, int row) {
            const QModelIndex index = m_tree->model()->index(row, 0, parent);
            if (index.data(keyRole).isValid())
                moved(m_tree->itemFromIndex(index));
        });
    // Not now: the selection is still changing.
    connect(m_tree, &QTreeWidget::currentItemChanged, this, [this](const QTreeWidgetItem* current) {
        if (current && m_newItem && current != m_newItem)
            QMetaObject::invokeMethod(this, &ShelfNodes::dropNewItem, Qt::QueuedConnection);
    });
    connect(&m_shelves, &Shelves::shelvesChanged, this, &ShelfNodes::remake);
    connect(&m_shelves, &Shelves::changed, this, &ShelfNodes::showShelfNames);
    connect(&m_shelves, &Shelves::loaded, this, &ShelfNodes::showShelfNames);
    remake();
}

void ShelfNodes::rebuild()
{
    const Selection selected = selection();
    {
        const QSignalBlocker blocker(m_tree);
        for (const Shelf& shelf : m_nodes)
            fill(shelf);
        m_newItem = nullptr;
        select(selected);
    }
    showCutOff();
    emit rebuilt();
}

void ShelfNodes::remake()
{
    const Selection selected = selection();
    {
        const QSignalBlocker blocker(m_tree);
        for (const Shelf& shelf : m_nodes) {
            shelf.panel->disconnect(this);
            while (shelf.node->childCount() > 0)
                removeNode(shelf.node->child(0));
            removeNode(shelf.node);
        }
        m_nodes.clear();
        m_newItem = nullptr;
        for (Panel* panel : m_shelves.panels())
            addShelf(*panel);
        select(selected);
    }
    showShelfNames();
    showCutOff();
    emit rebuilt();
}

void ShelfNodes::addShelf(Panel& panel)
{
    QTreeWidgetItem* node = addNode(*m_tree, m_stack, &m_workspace, { },
        new ShelfPage(m_shelves, panel, m_palette, &m_stack), shelfIcon);
    node->setFlags(node->flags() | Qt::ItemIsDropEnabled);
    m_nodes.push_back({ &panel, node });
    fill(m_nodes.back());
    node->setExpanded(true);
    connect(&panel, &Panel::widgetsChanged, this, &ShelfNodes::rebuild);
    connect(&panel, &Panel::renamed, this, &ShelfNodes::showName);
    connect(&panel, &Panel::cutOffChanged, this, &ShelfNodes::showCutOff);
}

void ShelfNodes::fill(const Shelf& shelf)
{
    while (shelf.node->childCount() > 0)
        removeNode(shelf.node->child(0));
    Panel& panel = *shelf.panel;
    for (const QString& key : panel.order()) {
        ShelfWidget* widget = panel.widget(key);
        QWidget* own = widget ? widget->settingsPage() : nullptr;
        auto* page = new ItemPage(m_shelves, panel, key, own, m_palette.edited(), &m_stack);
        QTreeWidgetItem* node = addNode(*m_tree, m_stack, shelf.node, panel.name(key), page);
        node->setData(0, keyRole, key);
        node->setFlags(node->flags() | Qt::ItemIsDragEnabled);
        if (!widget)
            node->setForeground(0, m_tree->palette().color(QPalette::Disabled, QPalette::Text));
    }
}

const ShelfNodes::Shelf* ShelfNodes::shelfOf(const QTreeWidgetItem* node) const
{
    for (const Shelf& shelf : m_nodes)
        if (node && (node == shelf.node || node->parent() == shelf.node))
            return &shelf;
    return nullptr;
}

ShelfNodes::Selection ShelfNodes::selection() const
{
    QTreeWidgetItem* current = m_tree->currentItem();
    if (const Shelf* shelf = shelfOf(current))
        return { shelf->panel, keyOf(current), nullptr };
    return { nullptr, { }, current };
}

// An item that is gone leaves its shelf selected, and a shelf that is gone the first one.
void ShelfNodes::select(const Selection& selected)
{
    QTreeWidgetItem* target = selected.other;
    for (const Shelf& shelf : m_nodes) {
        if (shelf.panel != selected.panel)
            continue;
        target = shelf.node;
        for (int i = 0; i < shelf.node->childCount(); ++i)
            if (!selected.key.isEmpty() && keyOf(shelf.node->child(i)) == selected.key)
                target = shelf.node->child(i);
    }
    if (!target)
        target = m_nodes.empty() ? &m_workspace : m_nodes.front().node;
    m_tree->setCurrentItem(target);
}

QTreeWidgetItem* ShelfNodes::nodeOf(Qt::Edge edge, const QString& key) const
{
    const Panel* panel = m_shelves.panel(edge);
    for (const Shelf& shelf : m_nodes) {
        if (shelf.panel != panel)
            continue;
        if (key.isEmpty())
            return shelf.node;
        for (int i = 0; i < shelf.node->childCount(); ++i)
            if (keyOf(shelf.node->child(i)) == key)
                return shelf.node->child(i);
    }
    return nullptr;
}

bool ShelfNodes::canAdd(const QTreeWidgetItem* node) const
{
    if (node == &m_workspace)
        return m_shelves.panels().size() < std::size(edges);
    const Shelf* shelf = shelfOf(node);
    return shelf && (node == shelf->node || node->data(0, keyRole).isValid());
}

QString ShelfNodes::keyAfter(QTreeWidgetItem* node) const
{
    const QTreeWidgetItem* shelf = node->parent();
    for (int i = shelf->indexOfChild(node) + 1; i < shelf->childCount(); ++i)
        if (const QString key = keyOf(shelf->child(i)); !key.isEmpty())
            return key;
    return { };
}

void ShelfNodes::showName(const QString& key)
{
    for (const Shelf& shelf : m_nodes)
        for (int i = 0; i < shelf.node->childCount(); ++i)
            if (keyOf(shelf.node->child(i)) == key)
                shelf.node->child(i)->setText(0, shelf.panel->name(key));
}

void ShelfNodes::showShelfNames()
{
    for (const Shelf& shelf : m_nodes)
        if (const ShelfConfig* config = m_shelves.configOf(shelf.panel))
            shelf.node->setText(0, ShelfPage::title(*config));
}

void ShelfNodes::showCutOff()
{
    for (const Shelf& shelf : m_nodes) {
        for (int i = 0; i < shelf.node->childCount(); ++i) {
            QTreeWidgetItem* node = shelf.node->child(i);
            const QString key = keyOf(node);
            if (key.isEmpty())
                continue;
            const bool cutOff = shelf.panel->cutOff().contains(key);
            node->setIcon(0,
                cutOff ? QIcon(warningIcon)
                       : QIcon(m_catalog.treeIcon(m_shelves.config().typeOf(key))));
            node->setToolTip(0, cutOff ? u"Cut off"_s : QString());
        }
    }
}

void ShelfNodes::addEmptyShelf(bool last)
{
    std::vector<Qt::Edge> free;
    std::ranges::copy_if(
        edges, std::back_inserter(free), [this](Qt::Edge edge) { return !m_shelves.panel(edge); });
    if (free.empty())
        return;
    const Qt::Edge edge = last ? free.back() : free.front();
    m_shelves.add(edge);
    m_tree->setCurrentItem(nodeOf(edge));
}

void ShelfNodes::add(bool after)
{
    QTreeWidgetItem* beside = m_tree->currentItem();
    dropNewItem();
    if (beside == &m_workspace) {
        addEmptyShelf(after);
        return;
    }
    const Shelf* shelf = shelfOf(beside);
    if (!shelf)
        return;
    Panel* panel = shelf->panel;
    QTreeWidgetItem* parent = shelf->node;
    const int row = beside == parent ? (after ? parent->childCount() : 0)
                                     : parent->indexOfChild(beside) + (after ? 1 : 0);
    const Palette& palette = m_palette.edited();
    auto* types = new NewItemPage(m_shelves, *panel, palette, &m_stack);
    connect(types, &NewItemPage::chosen, this,
        [this, panel](const QString& type) { place(*panel, type, keyAfter(m_newItem)); });
    connect(types, &NewItemPage::browsed, this, &ShelfNodes::browse);
    m_newItem = addNode(*m_tree, m_stack, parent, u"New Item"_s,
        nodePage(palette, u"New Item"_s, newItemLarge, u"Please choose the type of this item."_s,
            types, &m_stack),
        newItemIcon);
    parent->insertChild(row, parent->takeChild(parent->childCount() - 1));
    m_tree->setCurrentItem(m_newItem);
}

void ShelfNodes::dropNewItem()
{
    if (!m_newItem || m_newItem == m_tree->currentItem())
        return;
    removeNode(std::exchange(m_newItem, nullptr));
}

void ShelfNodes::place(Panel& panel, const QString& type, const QString& before)
{
    Config& config = m_shelves.config();
    const QString key = config.newKey(type, config.placed());
    config.setType(key, type);
    panel.put(key, before);
    if (QTreeWidgetItem* node = nodeOf(panel.side(), key))
        m_tree->setCurrentItem(node);
}

void ShelfNodes::browse(const QString& file)
{
    const QString type = m_catalog.add(file, pluginDirectories().last());
    if (type.isEmpty())
        return;
    // Taken first: widgets that setOffered makes rebuild the nodes, the New Item with them.
    Panel& panel = *shelfOf(m_newItem)->panel;
    const QString before = keyAfter(m_newItem);
    m_shelves.setOffered(m_catalog.offered(m_services));
    if (m_shelves.fitting(panel.side()).contains(type))
        place(panel, type, before);
    else
        qWarning("%s: cannot be added here", qUtf8Printable(type));
}

void ShelfNodes::moved(QTreeWidgetItem* node)
{
    const Shelf* shelf = shelfOf(node);
    if (!shelf)
        return;
    const QString key = keyOf(node);
    const QString before = keyAfter(node);
    if (shelf->panel->order().contains(key)) {
        shelf->panel->put(key, before);
        m_tree->setCurrentItem(node);
        return;
    }
    // Not while the tree is still dropping: the move makes the nodes again.
    QMetaObject::invokeMethod(
        this, [this, key, to = shelf->panel->side(), before] { moveAcross(key, to, before); },
        Qt::QueuedConnection);
}

void ShelfNodes::moveAcross(const QString& key, Qt::Edge to, const QString& before)
{
    if (!m_shelves.moveItem(key, to, before))
        rebuild();
    for (const Qt::Edge edge : edges)
        if (QTreeWidgetItem* node = nodeOf(edge, key))
            m_tree->setCurrentItem(node);
}
