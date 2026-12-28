#include "settings/layoutpage.h"
#include "panel/shelves.h"
#include "settings/paletteeditor.h"
#include "settings/placement.h"

#include <QCheckBox>
#include <QSignalBlocker>
#include <QSpinBox>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace {

// Photon's picture is 27 px from its section's left edge and 13 under the strip, in a section of
// 147 px (settings-shelf.png).
constexpr int pictureLeft = 27;
constexpr int pictureTop = 13;
constexpr int pictureRight = 29;

} // namespace

LayoutPage::LayoutPage(Shelves& shelves, Panel& panel, PaletteEditor& palette, QWidget* parent)
    : Sections(palette.edited(), parent)
    , m_shelves(shelves)
    , m_panel(&panel)
    , m_palette(palette)
    , m_placement(new Placement(this))
    , m_open(new QCheckBox(u"Shelf is Open"_s, this))
    , m_autoShow(new QCheckBox(u"Auto-Show"_s, this))
    , m_increments(new QCheckBox(u"Resize by Standard Increments"_s, this))
    , m_corners(new QCheckBox(u"Owns Corners"_s, this))
    , m_spacing(new QSpinBox(this))
{
    auto* placement = new Section(u"Placement"_s, palette.edited(), this);
    placement->setInsets(pictureLeft, pictureTop, pictureRight);
    placement->body()->addWidget(m_placement, 0, Qt::AlignLeft);
    auto* options = new Section(u"Options"_s, palette.edited(), this);
    auto* rows = new Rows;
    options->body()->addLayout(rows);
    m_spacing->setRange(0, tallestSpacing);
    m_spacing->setAlignment(Qt::AlignRight);
    fixSpinWidth(*m_spacing);
    m_spacing->setKeyboardTracking(false);
    rows->add(m_open);
    rows->add(m_autoShow);
    rows->add(m_increments);
    rows->add(m_corners);
    rows->add(u"Spacing:"_s, m_spacing);
    add(placement);
    add(options, 1);

    connect(m_placement, &Placement::chosen, this, &LayoutPage::setSide);
    keep(m_open, &ShelfConfig::open, &Panel::setOpen);
    keep(m_autoShow, &ShelfConfig::autoShow, &Panel::setAutoShow);
    keep(m_increments, &ShelfConfig::standardIncrements, &Panel::setStandardIncrements);
    connect(m_corners, &QCheckBox::toggled, this, [this](bool on) {
        if (shelf()) {
            const bool horizontal = isHorizontal(m_panel->side()) == on;
            m_shelves.setCorners(horizontal ? Qt::Horizontal : Qt::Vertical);
            m_shelves.save();
        }
    });
    connect(m_spacing, &QSpinBox::valueChanged, this, [this](int spacing) {
        if (ShelfConfig* shelf = this->shelf()) {
            shelf->spacing = spacing;
            m_panel->setSpacing(spacing);
            m_shelves.save();
        }
    });
    // A config read again from disk has options of its own, and another shelf's page can take the
    // corners.
    connect(&m_shelves, &Shelves::loaded, this, &LayoutPage::refresh);
    connect(&m_shelves, &Shelves::changed, this, &LayoutPage::refresh);
    connect(&m_palette, &PaletteEditor::changed, this, &LayoutPage::refresh);
    refresh();
}

void LayoutPage::keep(QCheckBox* box, bool ShelfConfig::* option, void (Panel::*set)(bool))
{
    connect(box, &QCheckBox::toggled, this, [this, option, set](bool on) {
        if (ShelfConfig* shelf = this->shelf()) {
            shelf->*option = on;
            (m_panel->*set)(on);
            m_shelves.save();
        }
    });
}

ShelfConfig* LayoutPage::shelf() const { return m_shelves.configOf(m_panel); }

void LayoutPage::refresh()
{
    const QSignalBlocker open(m_open);
    const QSignalBlocker autoShow(m_autoShow);
    const QSignalBlocker increments(m_increments);
    const QSignalBlocker corners(m_corners);
    const QSignalBlocker spacing(m_spacing);
    m_placement->setColors(m_palette.edited());
    if (const ShelfConfig* shelf = this->shelf()) {
        const Qt::Edge side = m_panel->side();
        QList<Qt::Edge> taken;
        for (const auto& [edge, other] : m_shelves.config().shelves)
            if (edge != side)
                taken.append(edge);
        m_placement->setTaken(taken);
        m_placement->setEdge(side);
        m_corners->setChecked(m_shelves.config().corners == orientation(side));
        m_corners->setEnabled(std::ranges::any_of(
            taken, [side](Qt::Edge edge) { return orientation(edge) != orientation(side); }));
        m_open->setChecked(shelf->open);
        m_autoShow->setChecked(shelf->autoShow);
        m_increments->setChecked(shelf->standardIncrements);
        m_spacing->setValue(shelf->spacing);
    }
}

void LayoutPage::setSide(Qt::Edge side)
{
    if (shelf() && m_shelves.move(m_panel->side(), side))
        m_shelves.save();
    else
        refresh();
}
