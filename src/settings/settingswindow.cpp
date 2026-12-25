#include "settings/settingswindow.h"
#include "paint/bevel.h"
#include "paint/font.h"
#include "palette/palette.h"
#include "panel/shelves.h"
#include "panel/windowclass.h"
#include "settings/asktosave.h"
#include "settings/exportspage.h"
#include "settings/historypage.h"
#include "settings/imagepage.h"
#include "settings/itemheader.h"
#include "settings/paletteeditor.h"
#include "settings/palettepage.h"
#include "settings/presetspage.h"
#include "settings/shelfnodes.h"
#include "settings/shelftree.h"
#include "settings/workspacepage.h"

#include <QCloseEvent>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QPushButton>
#include <QShowEvent>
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
// The tree's icons, Photon's own.
constexpr QLatin1StringView allShelvesIcon = ":/icons/settings/tree/tree_all-shelves.png"_L1;
constexpr QLatin1StringView workspaceIcon = ":/icons/settings/tree/tree_workspace.png"_L1;
constexpr QLatin1StringView paletteIcon = ":/icons/settings/tree/palette.png"_L1;
constexpr QLatin1StringView generateIcon = ":/icons/settings/tree/generate.png"_L1;
constexpr QLatin1StringView presetsIcon = ":/icons/settings/tree/palette_presets.png"_L1;
constexpr QLatin1StringView historyIcon = ":/icons/settings/tree/palette_history.png"_L1;
constexpr QLatin1StringView exportsIcon = ":/icons/settings/tree/palette_exports.png"_L1;
// The pages' large icons.
constexpr QLatin1StringView allShelvesLarge = ":/icons/settings/big/all_shelves.png"_L1;
constexpr QLatin1StringView workspaceLarge = ":/icons/settings/big/workspace.png"_L1;
constexpr QLatin1StringView paletteLarge = ":/icons/settings/big/palette.png"_L1;
constexpr QLatin1StringView generateLarge = ":/icons/settings/big/palette_generate.png"_L1;
constexpr QLatin1StringView presetsLarge = ":/icons/settings/big/palette_presets.png"_L1;
constexpr QLatin1StringView historyLarge = ":/icons/settings/big/palette_history.png"_L1;
constexpr QLatin1StringView exportsLarge = ":/icons/settings/big/palette_exports.png"_L1;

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

SettingsWindow::SettingsWindow(
    Shelves& shelves, PaletteEditor& palette, Catalog& catalog, const Services& services)
    : m_shelves(shelves)
    , m_opened(shelves.config())
    , m_palette(palette)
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
    setWindowTitle(u"Muon settings[*]"_s);
    paint::FontChoice text = paint::textChoice();
    text.points = textPoints;
    setFont(paint::font(text));
    makeTree(catalog, services);
    makeFrame();

    connect(m_tree, &QTreeWidget::currentItemChanged, this, &SettingsWindow::showPage);
    connect(m_before, &QPushButton::clicked, this, [this] { m_nodes->addBeside(false); });
    connect(m_after, &QPushButton::clicked, this, [this] { m_nodes->addBeside(true); });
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
    connect(&m_shelves, &Shelves::changed, this, &SettingsWindow::refreshState);
    refreshState();
}

void SettingsWindow::makeTree(Catalog& catalog, const Services& services)
{
    m_tree->setDragDropMode(QAbstractItemView::InternalMove);
    // The tree takes a drop between top-level nodes unless its root says no.
    m_tree->invisibleRootItem()->setFlags(Qt::NoItemFlags);
    const Palette& palette = m_palette.edited();
    QTreeWidgetItem* all = addNode(*m_tree, *m_stack, nullptr, u"All Shelves"_s,
        nodePage(palette, u"All Shelves"_s, allShelvesLarge,
            u"This item describes your global settings."_s, nullptr, m_stack),
        allShelvesIcon);
    QTreeWidgetItem* workspace = addNode(*m_tree, *m_stack, all, u"Workspace"_s,
        nodePage(palette, u"Workspace"_s, workspaceLarge, QString(),
            workspacePage(m_shelves, palette, m_stack), m_stack),
        workspaceIcon);
    QTreeWidgetItem* palettes = addNode(*m_tree, *m_stack, workspace, u"Palette"_s,
        nodePage(palette, u"Palette"_s, paletteLarge,
            u"<i>Grey, dear friend, is all theory,<br>and green the golden tree of life.</i>"
            "<p align=\"right\">— Goethe, Faust</p>"_s,
            new PalettePage(m_palette, m_stack), m_stack),
        paletteIcon);
    addNode(*m_tree, *m_stack, palettes, u"Generate"_s,
        nodePage(palette, u"Generate"_s, generateLarge,
            u"Drag & drop an image to extract colors."_s, new ImagePage(m_palette, m_stack),
            m_stack),
        generateIcon);
    addNode(*m_tree, *m_stack, palettes, u"Presets"_s,
        nodePage(palette, u"Presets"_s, presetsLarge, u"Load and save colorschemes."_s,
            new PresetsPage(m_palette, m_stack), m_stack),
        presetsIcon);
    addNode(*m_tree, *m_stack, palettes, u"History"_s,
        nodePage(palette, u"History"_s, historyLarge, u"All of your previous palettes."_s,
            new HistoryPage(m_palette, m_stack), m_stack),
        historyIcon);
    addNode(*m_tree, *m_stack, palettes, u"Exports"_s,
        nodePage(palette, u"Exports"_s, exportsLarge, u"Apply loaded theme to programs."_s,
            new ExportsPage(m_palette, m_shelves, m_stack), m_stack),
        exportsIcon);
    m_tree->expandAll();
    // The Shelf nodes go last under the Workspace.
    m_nodes = new ShelfNodes(m_shelves, m_palette, catalog, services, *workspace, *m_stack, this);
    connect(m_nodes, &ShelfNodes::rebuilt, this, &SettingsWindow::showPage);
    showPage();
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
    m_nodes->rebuild();
    // Not a return from being minimized, which opens nothing.
    if (!event->spontaneous()) {
        m_opened = m_shelves.config();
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

void SettingsWindow::select(Qt::Edge shelf, const QString& key)
{
    if (QTreeWidgetItem* node = m_nodes->nodeOf(shelf, key))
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

void SettingsWindow::showPage()
{
    const QTreeWidgetItem* current = m_tree->currentItem();
    if (!current)
        return;
    m_stack->setCurrentWidget(pageOf(current));
    const bool beside = m_nodes->canAddBeside(current);
    m_before->setEnabled(beside);
    m_after->setEnabled(beside);
}

bool SettingsWindow::changed() const
{
    return m_shelves.config() != m_opened || m_palette.unsaved();
}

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
    m_opened = m_shelves.config();
    refreshState();
    return true;
}

void SettingsWindow::undoChanges()
{
    m_palette.revert();
    m_shelves.load(m_opened);
    m_shelves.save();
    refreshState();
}
