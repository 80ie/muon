#include "settings/layoutpage.h"
#include "panel/shelves.h"
#include "settings/paletteeditor.h"
#include "settings/placement.h"

#include <QCheckBox>
#include <QSignalBlocker>
#include <QSpinBox>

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
    , m_increments(new QCheckBox(u"Resize by Standard Increments"_s, this))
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
    m_spacing->setFixedWidth(spinWidth);
    m_spacing->setKeyboardTracking(false);
    rows->add(m_increments);
    rows->add(u"Spacing:"_s, m_spacing);
    add(placement);
    add(options, 1);

    connect(m_placement, &Placement::chosen, this, &LayoutPage::setSide);
    connect(m_increments, &QCheckBox::toggled, this, [this](bool on) {
        if (ShelfConfig* shelf = this->shelf()) {
            shelf->standardIncrements = on;
            m_panel->setStandardIncrements(on);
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
    // A config read again from disk has options of its own.
    connect(&m_shelves, &Shelves::loaded, this, &LayoutPage::refresh);
    connect(&m_palette, &PaletteEditor::changed, this, &LayoutPage::refresh);
    refresh();
}

ShelfConfig* LayoutPage::shelf() const { return m_shelves.configOf(m_panel); }

void LayoutPage::refresh()
{
    const QSignalBlocker increments(m_increments);
    const QSignalBlocker spacing(m_spacing);
    m_placement->setColors(m_palette.edited());
    if (const ShelfConfig* shelf = this->shelf()) {
        QList<Qt::Edge> taken;
        for (const auto& [edge, other] : m_shelves.config().shelves)
            if (edge != m_panel->side())
                taken.append(edge);
        m_placement->setTaken(taken);
        m_placement->setEdge(m_panel->side());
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
