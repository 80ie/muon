#include "settings/settingswindow.h"
#include "panel/panel.h"
#include "panel/windowclass.h"
#include "settings/asktosave.h"
#include "settings/exportspage.h"
#include "settings/historypage.h"
#include "settings/imagepage.h"
#include "settings/itempage.h"
#include "settings/layoutpage.h"
#include "settings/paletteeditor.h"
#include "settings/palettepage.h"
#include "settings/presetspage.h"
#include "widgets/shelfwidget.h"

#include <QCloseEvent>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QScreen>
#include <QSignalBlocker>
#include <QStackedWidget>
#include <QTreeWidget>
#include <QVBoxLayout>

using namespace Qt::StringLiterals;

namespace {

constexpr int treeWidth = 240;
constexpr int keyRole = Qt::UserRole;
constexpr int pageRole = Qt::UserRole + 1;

QWidget* pageOf(const QTreeWidgetItem* node) { return node->data(0, pageRole).value<QWidget*>(); }

} // namespace

SettingsWindow::SettingsWindow(Panel& panel, Config& config, PaletteEditor& palette)
    : m_panel(panel)
    , m_config(config)
    , m_configPath(palette.dir().filePath(u"config.toml"_s))
    , m_palette(palette)
    , m_tree(new QTreeWidget(this))
    , m_stack(new QStackedWidget(this))
    , m_empty(new QWidget(m_stack))
    , m_state(new QLabel(this))
    , m_revert(new QPushButton(u"Revert"_s, this))
    , m_save(new QPushButton(u"Save"_s, this))
{
    setWindowTitle(u"Jian settings[*]"_s);
    m_tree->setColumnCount(2);
    m_tree->setHeaderHidden(true);
    QTreeWidgetItem* all = addNode(nullptr, u"All Shelves"_s, m_empty);
    QTreeWidgetItem* workspace = addNode(all, u"Workspace"_s, m_empty);
    workspace->setText(1, QGuiApplication::primaryScreen()->name());
    auto* layoutPage = new LayoutPage(panel, config, m_configPath, m_stack);
    m_shelf = addNode(workspace, u"Shelf"_s, layoutPage);
    QTreeWidgetItem* palettes = addNode(nullptr, u"Palette"_s, new PalettePage(palette, m_stack));
    addNode(palettes, u"From image"_s, new ImagePage(palette, m_stack));
    addNode(palettes, u"Presets"_s, new PresetsPage(palette, m_stack));
    addNode(palettes, u"History"_s, new HistoryPage(palette, m_stack));
    addNode(palettes, u"Exports"_s, new ExportsPage(palette, config, m_configPath, m_stack));
    m_tree->expandAll();
    makeWidgetPages();
    m_tree->setFixedWidth(treeWidth);

    auto* pages = new QHBoxLayout;
    pages->addWidget(m_tree);
    pages->addWidget(m_stack, 1);
    auto* footer = new QHBoxLayout;
    footer->addWidget(m_state, 1);
    footer->addWidget(m_revert);
    footer->addWidget(m_save);
    auto* layout = new QVBoxLayout(this);
    layout->addLayout(pages, 1);
    layout->addLayout(footer);

    connect(m_tree, &QTreeWidget::currentItemChanged, this, &SettingsWindow::showPage);
    connect(m_revert, &QPushButton::clicked, &m_palette, &PaletteEditor::revert);
    connect(m_save, &QPushButton::clicked, this, [this] {
        if (!m_palette.save())
            m_state->setText(u"Save failed"_s);
    });
    connect(&m_palette, &PaletteEditor::changed, this, &SettingsWindow::refreshState);
    connect(&m_panel, &Panel::widgetsChanged, this, &SettingsWindow::makeWidgetPages);
    connect(&m_panel, &Panel::renamed, this, &SettingsWindow::showName);
    connect(&m_panel, &Panel::sideSwitched, this, &SettingsWindow::showEdge);
    connect(layoutPage, &LayoutPage::sideChanged, this, &SettingsWindow::showEdge);
    refreshState();
}

// Qt has made the window by now and has yet to map it.
void SettingsWindow::showEvent(QShowEvent*)
{
    setWindowClass(winId(), QGuiApplication::applicationName() + u"-settings"_s);
    makeWidgetPages();
}

void SettingsWindow::closeEvent(QCloseEvent* event)
{
    if (!m_palette.unsaved())
        return;
    event->ignore();
    askToSave(this, m_palette, [this] { close(); });
}

QTreeWidgetItem* SettingsWindow::addNode(
    QTreeWidgetItem* parent, const QString& name, QWidget* page)
{
    auto* node = parent ? new QTreeWidgetItem(parent) : new QTreeWidgetItem(m_tree);
    node->setText(0, name);
    node->setData(0, pageRole, QVariant::fromValue(page));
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
        while (const QTreeWidgetItem* node = m_shelf->takeChild(0)) {
            delete pageOf(node);
            delete node;
        }
        for (const QString& key : m_panel.order()) {
            ShelfWidget* widget = m_panel.widget(key);
            QWidget* own = widget ? widget->settingsPage() : nullptr;
            auto* page = new ItemPage(m_panel, m_config, m_configPath, key, own, m_stack);
            QTreeWidgetItem* node = addNode(m_shelf, m_panel.name(key), page);
            node->setData(0, keyRole, key);
            if (key == shown)
                target = node;
        }
        m_tree->setCurrentItem(target ? target : m_shelf);
    }
    showEdge();
    m_tree->resizeColumnToContents(0);
    m_tree->resizeColumnToContents(1);
    showPage();
}

void SettingsWindow::showName(const QString& key)
{
    for (int i = 0; i < m_shelf->childCount(); ++i)
        if (QTreeWidgetItem* node = m_shelf->child(i); node->data(0, keyRole).toString() == key) {
            node->setText(0, m_panel.name(key));
            m_tree->resizeColumnToContents(0);
        }
}

void SettingsWindow::showPage()
{
    if (const QTreeWidgetItem* current = m_tree->currentItem())
        m_stack->setCurrentWidget(pageOf(current));
}

void SettingsWindow::showEdge()
{
    m_shelf->setText(1, m_panel.side() == Qt::LeftEdge ? u"left"_s : u"right"_s);
}

void SettingsWindow::refreshState()
{
    const bool unsaved = m_palette.unsaved();
    m_state->setText(unsaved ? u"Unsaved changes"_s : QString());
    m_revert->setEnabled(unsaved);
    m_save->setEnabled(unsaved);
    setWindowModified(unsaved);
}
