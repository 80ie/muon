#include "settings/settingswindow.h"
#include "paint/bevel.h"
#include "paint/font.h"
#include "palette/palette.h"
#include "panel/config.h"
#include "panel/panel.h"
#include "panel/windowclass.h"
#include "sdk/services.h"
#include "settings/asktosave.h"
#include "settings/exportspage.h"
#include "settings/historypage.h"
#include "settings/imagepage.h"
#include "settings/itemheader.h"
#include "settings/itempage.h"
#include "settings/layoutpage.h"
#include "settings/newitempage.h"
#include "settings/paletteeditor.h"
#include "settings/palettepage.h"
#include "settings/presetspage.h"
#include "settings/shelftree.h"
#include "widgets/catalog.h"
#include "widgets/shelfwidget.h"

#include <QCloseEvent>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QPainter>
#include <QPushButton>
#include <QShowEvent>
#include <QSignalBlocker>
#include <QStackedWidget>
#include <QVBoxLayout>

#include <utility>

using namespace Qt::StringLiterals;

namespace {

// Photon's sizes, in its pixels.
constexpr int desktopWidth = 226;
constexpr int wellHeight = 32;
// A button's cell is its outline and an etch round it.
constexpr QSize wideButton(74, 27);
constexpr QSize narrowButton(55, 25);
// The text of Photon's settings is TextFont09, a point over the shelf's.
constexpr int textPoints = 9;
constexpr int titleIndent = 3;
constexpr int titleBaseline = 12;
constexpr int labelTop = 2;
constexpr int keyRole = Qt::UserRole;
// The tree's icons, Photon's own.
constexpr QLatin1StringView allShelvesIcon = ":/icons/settings_tree_all-shelves.png"_L1;
constexpr QLatin1StringView workspaceIcon = ":/icons/settings_tree_shelf-set.png"_L1;
constexpr QLatin1StringView shelfIcon = ":/icons/settings_tree_shelf.png"_L1;
constexpr QLatin1StringView newItemIcon = ":/icons/bin__shelf__db.wgtp__012.png"_L1;
constexpr QLatin1StringView warningIcon = ":/icons/warning.png"_L1;
// The pages' large icons.
constexpr QLatin1StringView allShelvesLarge = ":/icons/bin__shelf__Icon.wgti__001.png"_L1;
constexpr QLatin1StringView shelfLarge = ":/icons/bin__shelf__new_shelf.wgtp__000.png"_L1;
constexpr QLatin1StringView newItemLarge = ":/icons/bin__shelf__new_plugin.wgtp__000.png"_L1;

// A node and the page it shows. A drag writes a node's data out, which a page pointer cannot be.
struct Node : QTreeWidgetItem {
    explicit Node(QWidget* page)
        : page(page)
    {
    }

    QWidget* const page;
};

QWidget* pageOf(const QTreeWidgetItem* node) { return static_cast<const Node*>(node)->page; }

QPushButton* makeButton(const QString& text, const QSize& size, QWidget* parent)
{
    auto* button = new QPushButton(text, parent);
    button->setFixedSize(size);
    return button;
}

// The pane `r` with its title.
void paintPane(QPainter& p, const QRect& r, const QString& title, const Palette& palette)
{
    paint::pane(p, r, palette);
    const QRect strip(r.left(), r.top() + 1, r.width(), paint::stripHeight);
    paint::strip(p, strip, palette);
    p.setPen(palette.ink);
    p.drawText(strip.left() + 1 + titleIndent, strip.top() + titleBaseline, title);
}

} // namespace

SettingsWindow::SettingsWindow(Panel& panel, Config& config, PaletteEditor& palette,
    Catalog& catalog, const Services& services)
    : m_panel(panel)
    , m_config(config)
    , m_opened(config)
    , m_configPath(palette.dir().filePath(u"config.toml"_s))
    , m_palette(palette)
    , m_catalog(catalog)
    , m_services(services)
    , m_left(new QWidget(this))
    , m_right(new QWidget(this))
    , m_well(new QWidget(this))
    , m_tree(new ShelfTree(palette.edited(), m_left))
    , m_stack(new QStackedWidget(m_right))
    , m_before(makeButton(u"Before"_s, narrowButton, m_left))
    , m_after(makeButton(u"After"_s, narrowButton, m_left))
    , m_state(new QLabel(m_well))
    , m_cancel(makeButton(u"Cancel"_s, wideButton, m_well))
    , m_apply(makeButton(u"Apply"_s, wideButton, m_well))
    , m_done(makeButton(u"Done"_s, wideButton, m_well))
{
    setWindowTitle(u"Jian settings[*]"_s);
    paint::FontChoice text = paint::textChoice();
    text.points = textPoints;
    setFont(paint::font(text));
    makeTree();
    makeFrame();

    connect(m_tree, &QTreeWidget::currentItemChanged, this, &SettingsWindow::showPage);
    // A drop takes the node out of the shelf and puts it in again. Only items under the shelf have
    // keys, and makeWidgetPages gives a node its key once it is in.
    connect(m_tree->model(), &QAbstractItemModel::rowsInserted, this,
        [this](const QModelIndex& parent, int row) {
            if (m_tree->model()->index(row, 0, parent).data(keyRole).isValid())
                moved(m_shelf->child(row));
        });
    connect(m_before, &QPushButton::clicked, this, [this] { addBeside(false); });
    connect(m_after, &QPushButton::clicked, this, [this] { addBeside(true); });
    connect(m_cancel, &QPushButton::clicked, this, [this] {
        undoChanges();
        close();
    });
    connect(m_apply, &QPushButton::clicked, this, [this] { keepChanges(); });
    connect(m_done, &QPushButton::clicked, this, [this] {
        if (keepChanges())
            close();
    });
    connect(&m_palette, &PaletteEditor::changed, this, &SettingsWindow::refreshState);
    connect(&m_panel, &Panel::arranged, this, &SettingsWindow::refreshState);
    connect(&m_panel, &Panel::renamed, this, &SettingsWindow::refreshState);
    connect(&m_panel, &Panel::widthDragged, this, &SettingsWindow::refreshState);
    connect(&m_panel, &Panel::widgetsChanged, this, &SettingsWindow::makeWidgetPages);
    connect(&m_panel, &Panel::renamed, this, &SettingsWindow::showName);
    connect(&m_panel, &Panel::cutOffChanged, this, &SettingsWindow::showCutOff);
    refreshState();
}

// The tree of nodes with their pages.
void SettingsWindow::makeTree()
{
    m_tree->setDragDropMode(QAbstractItemView::InternalMove);
    // The tree takes a drop between top-level nodes unless its root says no.
    m_tree->invisibleRootItem()->setFlags(Qt::NoItemFlags);
    const Palette& palette = m_palette.edited();
    QTreeWidgetItem* all = addNode(nullptr, u"All Shelves"_s,
        nodePage(palette, u"All Shelves"_s, allShelvesLarge,
            u"This item describes your global settings."_s, nullptr, m_stack),
        allShelvesIcon);
    QTreeWidgetItem* workspace = addNode(all, u"Workspace"_s,
        nodePage(palette, u"Workspace"_s, QString(), QString(), nullptr, m_stack), workspaceIcon);
    auto* layoutPage = new LayoutPage(m_panel, m_config, m_configPath, m_palette, m_stack);
    m_shelf = addNode(workspace, u"Shelf"_s,
        nodePage(palette, u"Shelf"_s, shelfLarge,
            u"A shelf is a resizable container which is attached to the edge of a workspace."_s,
            layoutPage, m_stack),
        shelfIcon);
    m_shelf->setFlags(m_shelf->flags() | Qt::ItemIsDropEnabled);
    QTreeWidgetItem* palettes = addNode(nullptr, u"Palette"_s, new PalettePage(m_palette, m_stack));
    addNode(palettes, u"From image"_s, new ImagePage(m_palette, m_stack));
    addNode(palettes, u"Presets"_s, new PresetsPage(m_palette, m_stack));
    addNode(palettes, u"History"_s, new HistoryPage(m_palette, m_stack));
    addNode(palettes, u"Exports"_s, new ExportsPage(m_palette, m_config, m_configPath, m_stack));
    m_tree->expandAll();
    makeWidgetPages();
}

// The margins and spacings are Photon's, measured in photon-look.md.
void SettingsWindow::makeFrame()
{
    m_tree->setFrameShape(QFrame::NoFrame);
    m_left->setFixedWidth(desktopWidth);
    m_well->setFixedHeight(wellHeight);

    // The tree has its outline and an etch round it.
    auto* box = new QVBoxLayout;
    box->setContentsMargins(2, 2, 2, 2);
    box->addWidget(m_tree);
    auto* add = new QHBoxLayout;
    add->setContentsMargins(7, 0, 2, 0);
    add->setSpacing(7);
    auto* label = new QLabel(u"Add Plug-In:"_s, m_left);
    label->setContentsMargins(0, labelTop, 0, 0);
    add->addWidget(label, 0, Qt::AlignTop);
    add->addStretch();
    add->addWidget(m_before);
    add->addWidget(m_after);
    auto* desktop = new QVBoxLayout(m_left);
    desktop->setContentsMargins(5, 1 + paint::stripHeight + 5, 6, 7);
    desktop->setSpacing(5);
    desktop->addLayout(box, 1);
    desktop->addLayout(add);

    auto* component = new QVBoxLayout(m_right);
    component->setContentsMargins(1, 1 + paint::stripHeight, 1, 1);
    component->addWidget(m_stack);

    auto* buttons = new QHBoxLayout(m_well);
    buttons->setContentsMargins(6, 3, 2, 2);
    buttons->setSpacing(2);
    buttons->addWidget(m_state, 1);
    buttons->addWidget(m_cancel);
    buttons->addWidget(m_apply);
    buttons->addWidget(m_done);

    auto* panes = new QHBoxLayout;
    panes->setSpacing(1);
    panes->addWidget(m_left);
    panes->addWidget(m_right, 1);
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(1, 1, 1, 0);
    layout->setSpacing(1);
    layout->addLayout(panes, 1);
    layout->addWidget(m_well);
}

void SettingsWindow::paintEvent(QPaintEvent*)
{
    const Palette& palette = m_palette.edited();
    QPainter p(this);
    paintPane(p, m_left->geometry(), u"Desktop"_s, palette);
    paintPane(p, m_right->geometry(), u"Selected Component"_s, palette);
    paint::well(p, m_well->geometry(), palette);
    const QRect tree(m_tree->mapTo(this, QPoint(0, 0)), m_tree->size());
    paint::etchedBox(p, tree.adjusted(-2, -2, 2, 2), palette);

    // The outline round the panes and under them, and between them.
    const int under = m_well->y() - 1;
    p.setPen(palette.outline);
    p.drawLine(0, 0, width() - 1, 0);
    p.drawLine(0, under, width() - 1, under);
    p.drawLine(0, 0, 0, height() - 1);
    p.drawLine(width() - 1, 0, width() - 1, height() - 1);
    const int divider = m_left->geometry().right() + 1;
    p.drawLine(divider, 0, divider, under);
}

// Qt has made the window by now and has yet to map it.
void SettingsWindow::showEvent(QShowEvent* event)
{
    setWindowClass(winId(), QGuiApplication::applicationName() + u"-settings"_s);
    makeWidgetPages();
    // Not a return from being minimized, which opens nothing.
    if (!event->spontaneous()) {
        m_opened = m_config;
        refreshState();
    }
}

void SettingsWindow::closeEvent(QCloseEvent* event)
{
    if (!changed())
        return;
    event->ignore();
    leave([this] { close(); });
}

void SettingsWindow::select(const QString& key)
{
    if (QTreeWidgetItem* node = key.isEmpty() ? nullptr : nodeOf(key))
        m_tree->setCurrentItem(node);
}

void SettingsWindow::leave(std::function<void()> then)
{
    if (!isVisible() || !changed())
        then();
    else
        askToSave(
            this, [this] { return keepChanges(); }, [this] { undoChanges(); }, std::move(then));
}

QTreeWidgetItem* SettingsWindow::addNode(
    QTreeWidgetItem* parent, const QString& name, QWidget* page, const QString& icon)
{
    auto* node = new Node(page);
    node->setText(0, name);
    if (!icon.isEmpty())
        node->setIcon(0, QIcon(icon));
    node->setFlags(node->flags() & ~(Qt::ItemIsDragEnabled | Qt::ItemIsDropEnabled));
    if (parent)
        parent->addChild(node);
    else
        m_tree->addTopLevelItem(node);
    if (m_stack->indexOf(page) < 0)
        m_stack->addWidget(page);
    return node;
}

void SettingsWindow::makeWidgetPages()
{
    QTreeWidgetItem* current = m_tree->currentItem();
    const bool onItem = current && current->parent() == m_shelf;
    const QString shown = onItem ? current->data(0, keyRole).toString() : QString();
    QTreeWidgetItem* target = onItem ? nullptr : current;
    {
        const QSignalBlocker blocker(m_tree);
        // Deleted later, since a page can be the one whose button asked for this.
        while (const QTreeWidgetItem* node = m_shelf->takeChild(0)) {
            pageOf(node)->deleteLater();
            delete node;
        }
        m_newItem = nullptr;
        for (const QString& key : m_panel.order()) {
            ShelfWidget* widget = m_panel.widget(key);
            QWidget* own = widget ? widget->settingsPage() : nullptr;
            auto* page = new ItemPage(
                m_panel, m_config, m_configPath, key, own, m_palette.edited(), m_stack);
            QTreeWidgetItem* node = addNode(m_shelf, m_panel.name(key), page);
            node->setData(0, keyRole, key);
            node->setFlags(node->flags() | Qt::ItemIsDragEnabled);
            if (!widget)
                node->setForeground(0, m_tree->palette().color(QPalette::Disabled, QPalette::Text));
            if (key == shown)
                target = node;
        }
        m_tree->setCurrentItem(target ? target : m_shelf);
    }
    showCutOff();
    showPage();
}

QTreeWidgetItem* SettingsWindow::nodeOf(const QString& key) const
{
    for (int i = 0; i < m_shelf->childCount(); ++i)
        if (m_shelf->child(i)->data(0, keyRole).toString() == key)
            return m_shelf->child(i);
    return nullptr;
}

QString SettingsWindow::keyAfter(QTreeWidgetItem* node) const
{
    for (int i = m_shelf->indexOfChild(node) + 1; i < m_shelf->childCount(); ++i)
        if (const QString key = m_shelf->child(i)->data(0, keyRole).toString(); !key.isEmpty())
            return key;
    return { };
}

void SettingsWindow::showName(const QString& key)
{
    if (QTreeWidgetItem* node = nodeOf(key))
        node->setText(0, m_panel.name(key));
}

void SettingsWindow::showCutOff()
{
    for (int i = 0; i < m_shelf->childCount(); ++i) {
        QTreeWidgetItem* node = m_shelf->child(i);
        const QString key = node->data(0, keyRole).toString();
        if (key.isEmpty())
            continue;
        const bool cutOff = m_panel.cutOff().contains(key);
        node->setIcon(0,
            cutOff ? QIcon(warningIcon) : QIcon(m_panel.catalog().treeIcon(m_config.typeOf(key))));
        node->setToolTip(0, cutOff ? u"Cut off"_s : QString());
    }
}

void SettingsWindow::showPage()
{
    const QTreeWidgetItem* current = m_tree->currentItem();
    if (!current)
        return;
    m_stack->setCurrentWidget(pageOf(current));
    const bool beside = current == m_shelf || current->data(0, keyRole).isValid();
    m_before->setEnabled(beside);
    m_after->setEnabled(beside);
    // Not now: the selection is still changing.
    if (m_newItem && current != m_newItem)
        QMetaObject::invokeMethod(this, &SettingsWindow::dropNewItem, Qt::QueuedConnection);
}

bool SettingsWindow::changed() const { return m_config != m_opened || m_palette.unsaved(); }

void SettingsWindow::refreshState()
{
    m_state->clear();
    setWindowModified(changed());
}

bool SettingsWindow::keepChanges()
{
    if (m_palette.unsaved() && !m_palette.save()) {
        m_state->setText(u"Save failed"_s);
        return false;
    }
    m_opened = m_config;
    refreshState();
    return true;
}

void SettingsWindow::undoChanges()
{
    m_palette.revert();
    m_config = m_opened;
    saveConfig(m_config, m_configPath);
    emit configRestored();
    refreshState();
}

void SettingsWindow::addBeside(bool after)
{
    QTreeWidgetItem* beside = m_tree->currentItem();
    dropNewItem();
    const int row = beside == m_shelf ? (after ? m_shelf->childCount() : 0)
                                      : m_shelf->indexOfChild(beside) + (after ? 1 : 0);
    auto* types = new NewItemPage(m_panel, m_palette.edited(), m_stack);
    connect(types, &NewItemPage::chosen, this, &SettingsWindow::place);
    connect(types, &NewItemPage::browsed, this, &SettingsWindow::browse);
    m_newItem = addNode(m_shelf, u"New Item"_s,
        nodePage(m_palette.edited(), u"New Item"_s, newItemLarge,
            u"Please choose the type of this item."_s, types, m_stack),
        newItemIcon);
    m_shelf->insertChild(row, m_shelf->takeChild(m_shelf->childCount() - 1));
    m_tree->setCurrentItem(m_newItem);
}

void SettingsWindow::dropNewItem()
{
    if (!m_newItem || m_newItem == m_tree->currentItem())
        return;
    pageOf(m_newItem)->deleteLater();
    delete std::exchange(m_newItem, nullptr);
}

void SettingsWindow::place(const QString& type)
{
    const QString key = m_config.newKey(type, m_panel.order());
    m_config.setType(key, type);
    m_panel.put(key, keyAfter(m_newItem));
    if (QTreeWidgetItem* node = nodeOf(key))
        m_tree->setCurrentItem(node);
}

void SettingsWindow::browse(const QString& file)
{
    const QString type = m_catalog.add(file, pluginDirectories().last());
    if (type.isEmpty())
        return;
    m_panel.setOffered(m_catalog.offered(m_services));
    if (m_panel.fitting().contains(type))
        place(type);
    else
        qWarning("%s: cannot be added here", qUtf8Printable(type));
}

void SettingsWindow::moved(QTreeWidgetItem* node)
{
    m_panel.put(node->data(0, keyRole).toString(), keyAfter(node));
    m_tree->setCurrentItem(node);
}
