#include "settings/shelfitems.h"
#include "palette/palette.h"
#include "panel/config.h"
#include "panel/panel.h"
#include "settings/itemheader.h"
#include "settings/itempage.h"
#include "settings/newitempage.h"
#include "settings/shelftree.h"
#include "widgets/catalog.h"
#include "widgets/shelfwidget.h"

#include <QIcon>
#include <QSignalBlocker>
#include <QStackedWidget>
#include <QTreeWidget>

#include <utility>

using namespace Qt::StringLiterals;

namespace {

constexpr int keyRole = Qt::UserRole;
constexpr QLatin1StringView newItemIcon = ":/icons/settings/tree/new_item.png"_L1;
constexpr QLatin1StringView warningIcon = ":/icons/settings/tree/warning.png"_L1;
constexpr QLatin1StringView newItemLarge = ":/icons/settings/big/plugin.png"_L1;

} // namespace

ShelfItems::ShelfItems(Panel& panel, Config& config, const QString& configPath,
    const Palette& palette, Catalog& catalog, const Services& services, QTreeWidgetItem& shelf,
    QStackedWidget& stack, QObject* parent)
    : QObject(parent)
    , m_panel(panel)
    , m_config(config)
    , m_configPath(configPath)
    , m_palette(palette)
    , m_catalog(catalog)
    , m_services(services)
    , m_shelf(shelf)
    , m_tree(shelf.treeWidget())
    , m_stack(stack)
{
    // A drop takes the node out of the shelf and puts it in again. Only items under the shelf have
    // keys, and rebuild gives a node its key once it is in.
    connect(m_tree->model(), &QAbstractItemModel::rowsInserted, this,
        [this](const QModelIndex& parent, int row) {
            if (m_tree->model()->index(row, 0, parent).data(keyRole).isValid())
                moved(m_shelf.child(row));
        });
    // Not now: the selection is still changing.
    connect(m_tree, &QTreeWidget::currentItemChanged, this, [this](const QTreeWidgetItem* current) {
        if (current && m_newItem && current != m_newItem)
            QMetaObject::invokeMethod(this, &ShelfItems::dropNewItem, Qt::QueuedConnection);
    });
    connect(&m_panel, &Panel::widgetsChanged, this, &ShelfItems::rebuild);
    connect(&m_panel, &Panel::renamed, this, &ShelfItems::showName);
    connect(&m_panel, &Panel::cutOffChanged, this, &ShelfItems::showCutOff);
}

void ShelfItems::rebuild()
{
    QTreeWidgetItem* current = m_tree->currentItem();
    const bool onItem = current && current->parent() == &m_shelf;
    const QString shown = onItem ? current->data(0, keyRole).toString() : QString();
    QTreeWidgetItem* target = onItem ? nullptr : current;
    {
        const QSignalBlocker blocker(m_tree);
        // Deleted later, since a page can be the one whose button asked for this.
        while (const QTreeWidgetItem* node = m_shelf.takeChild(0)) {
            pageOf(node)->deleteLater();
            delete node;
        }
        m_newItem = nullptr;
        for (const QString& key : m_panel.order()) {
            ShelfWidget* widget = m_panel.widget(key);
            QWidget* own = widget ? widget->settingsPage() : nullptr;
            auto* page
                = new ItemPage(m_panel, m_config, m_configPath, key, own, m_palette, &m_stack);
            QTreeWidgetItem* node = addNode(*m_tree, m_stack, &m_shelf, m_panel.name(key), page);
            node->setData(0, keyRole, key);
            node->setFlags(node->flags() | Qt::ItemIsDragEnabled);
            if (!widget)
                node->setForeground(0, m_tree->palette().color(QPalette::Disabled, QPalette::Text));
            if (key == shown)
                target = node;
        }
        m_tree->setCurrentItem(target ? target : &m_shelf);
    }
    showCutOff();
    emit rebuilt();
}

QTreeWidgetItem* ShelfItems::nodeOf(const QString& key) const
{
    for (int i = 0; i < m_shelf.childCount(); ++i)
        if (m_shelf.child(i)->data(0, keyRole).toString() == key)
            return m_shelf.child(i);
    return nullptr;
}

bool ShelfItems::canAddBeside(const QTreeWidgetItem* node) const
{
    return node == &m_shelf || node->data(0, keyRole).isValid();
}

QString ShelfItems::keyAfter(QTreeWidgetItem* node) const
{
    for (int i = m_shelf.indexOfChild(node) + 1; i < m_shelf.childCount(); ++i)
        if (const QString key = m_shelf.child(i)->data(0, keyRole).toString(); !key.isEmpty())
            return key;
    return { };
}

void ShelfItems::showName(const QString& key)
{
    if (QTreeWidgetItem* node = nodeOf(key))
        node->setText(0, m_panel.name(key));
}

void ShelfItems::showCutOff()
{
    for (int i = 0; i < m_shelf.childCount(); ++i) {
        QTreeWidgetItem* node = m_shelf.child(i);
        const QString key = node->data(0, keyRole).toString();
        if (key.isEmpty())
            continue;
        const bool cutOff = m_panel.cutOff().contains(key);
        node->setIcon(0,
            cutOff ? QIcon(warningIcon) : QIcon(m_panel.catalog().treeIcon(m_config.typeOf(key))));
        node->setToolTip(0, cutOff ? u"Cut off"_s : QString());
    }
}

void ShelfItems::addBeside(bool after)
{
    QTreeWidgetItem* beside = m_tree->currentItem();
    dropNewItem();
    const int row = beside == &m_shelf ? (after ? m_shelf.childCount() : 0)
                                       : m_shelf.indexOfChild(beside) + (after ? 1 : 0);
    auto* types = new NewItemPage(m_panel, m_palette, &m_stack);
    connect(types, &NewItemPage::chosen, this,
        [this](const QString& type) { place(type, keyAfter(m_newItem)); });
    connect(types, &NewItemPage::browsed, this, &ShelfItems::browse);
    m_newItem = addNode(*m_tree, m_stack, &m_shelf, u"New Item"_s,
        nodePage(m_palette, u"New Item"_s, newItemLarge, u"Please choose the type of this item."_s,
            types, &m_stack),
        newItemIcon);
    m_shelf.insertChild(row, m_shelf.takeChild(m_shelf.childCount() - 1));
    m_tree->setCurrentItem(m_newItem);
}

void ShelfItems::dropNewItem()
{
    if (!m_newItem || m_newItem == m_tree->currentItem())
        return;
    pageOf(m_newItem)->deleteLater();
    delete std::exchange(m_newItem, nullptr);
}

void ShelfItems::place(const QString& type, const QString& before)
{
    const QString key = m_config.newKey(type, m_panel.keys() + m_config.placed());
    m_config.setType(key, type);
    m_panel.put(key, before);
    if (QTreeWidgetItem* node = nodeOf(key))
        m_tree->setCurrentItem(node);
}

void ShelfItems::browse(const QString& file)
{
    const QString type = m_catalog.add(file, pluginDirectories().last());
    if (type.isEmpty())
        return;
    // Taken first: widgets that setOffered makes rebuild the nodes, the New Item with them.
    const QString before = keyAfter(m_newItem);
    m_panel.setOffered(m_catalog.offered(m_services));
    if (m_panel.fitting().contains(type))
        place(type, before);
    else
        qWarning("%s: cannot be added here", qUtf8Printable(type));
}

void ShelfItems::moved(QTreeWidgetItem* node)
{
    m_panel.put(node->data(0, keyRole).toString(), keyAfter(node));
    m_tree->setCurrentItem(node);
}
