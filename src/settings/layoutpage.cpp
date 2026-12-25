#include "settings/layoutpage.h"
#include "panel/config.h"
#include "panel/configtoml.h"
#include "panel/panel.h"
#include "settings/paletteeditor.h"
#include "settings/placement.h"

#include <QSignalBlocker>
#include <QSpinBox>

#include <utility>

using namespace Qt::StringLiterals;

namespace {

// Photon's picture is 27 px from its section's left edge and 13 under the strip, in a section of
// 147 px (settings-shelf.png).
constexpr int pictureLeft = 27;
constexpr int pictureTop = 13;
constexpr int pictureRight = 29;

} // namespace

LayoutPage::LayoutPage(
    Panel& panel, Config& config, QString configPath, PaletteEditor& palette, QWidget* parent)
    : Sections(palette.edited(), parent)
    , m_panel(panel)
    , m_config(config)
    , m_configPath(std::move(configPath))
    , m_palette(palette)
    , m_placement(new Placement(this))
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
    rows->add(u"Spacing:"_s, m_spacing);
    add(placement);
    add(options, 1);

    connect(m_placement, &Placement::chosen, this, &LayoutPage::setSide);
    connect(m_spacing, &QSpinBox::valueChanged, this, [this](int spacing) {
        m_config.shelves[m_panel.side()].spacing = spacing;
        m_panel.setSpacing(spacing);
        save();
    });
    // A config read again from disk arranges the panel anew, with its side and spacing.
    connect(&m_panel, &Panel::widgetsChanged, this, &LayoutPage::refresh);
    connect(&m_palette, &PaletteEditor::changed, this, &LayoutPage::refresh);
    refresh();
}

void LayoutPage::refresh()
{
    const QSignalBlocker blocker(m_spacing);
    m_placement->setColors(m_palette.edited());
    m_placement->setEdge(m_panel.side());
    m_spacing->setValue(m_config.shelves[m_panel.side()].spacing);
}

void LayoutPage::setSide(Qt::Edge side)
{
    // An edge that has a shelf of its own is taken.
    if (m_config.shelves.contains(side)) {
        refresh();
        return;
    }
    auto shelf = m_config.shelves.extract(m_panel.side());
    shelf.key() = side;
    m_config.shelves.insert(std::move(shelf));
    m_panel.setSide(side);
    save();
}

void LayoutPage::save() { saveConfig(m_config, m_configPath); }
