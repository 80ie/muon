#include "settings/palettepage.h"
#include "palette/palette.h"
#include "sdk/section.h"
#include "settings/colorselector.h"
#include "settings/colorwell.h"
#include "settings/paletteeditor.h"
#include "settings/rampstrip.h"

#include <QSignalBlocker>
#include <QSlider>
#include <QSpinBox>
#include <QVBoxLayout>

using namespace Qt::StringLiterals;

namespace {

// Slider steps per unit of an amount, and the most an amount reaches.
constexpr int amountSteps = 100;
constexpr int mostAmount = 2;
constexpr int mostPercent = 100;
// Photon's wells sit 9 px from their section's edge and 28 px apart (settings-taskbar.png).
constexpr int wellLeft = 9;
constexpr int wellGap = 6;

QSpinBox* addSpin(Rows& rows, const QString& label, int most)
{
    auto* box = new QSpinBox(rows.parentWidget());
    box->setRange(0, most);
    box->setAlignment(Qt::AlignRight);
    box->setFixedWidth(spinWidth);
    rows.add(label, box);
    return box;
}

// Puts back what choosing `tone` changes, as `before` had it, and nothing else.
void restoreTone(Palette& palette, int tone, const Palette& before)
{
    if (tone == 0) {
        palette.face = before.face;
        palette.chroma = before.chroma;
    } else if (const auto it = before.overrides.find(tone); it != before.overrides.end()) {
        palette.overrides[tone] = it->second;
    } else {
        palette.overrides.erase(tone);
    }
    if (tone == 0)
        for (const Grey& grey : greys)
            palette.*grey.color = before.*grey.color;
}

} // namespace

PalettePage::PalettePage(PaletteEditor& editor, QWidget* parent)
    : QWidget(parent)
    , m_editor(editor)
    , m_strip(new RampStrip(this))
{
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(ramp());
    layout->addWidget(colors(), 1);

    connect(m_strip, &RampStrip::clicked, this, &PalettePage::chooseTone);
    connect(m_strip, &RampStrip::resetRequested, this, &PalettePage::resetTone);
    connect(&m_editor, &PaletteEditor::changed, this, &PalettePage::refresh);
    refresh();
}

Sections* PalettePage::ramp()
{
    auto* row = new Sections(m_editor.edited(), this);
    row->add(face(), 1);
    row->add(shades());
    return row;
}

Sections* PalettePage::colors()
{
    auto* shelf = wells(u"Shelf"_s,
        { { u"Sunk"_s, &Palette::sunk }, { u"Outline"_s, &Palette::outline },
            { u"Glyph"_s, &Palette::glyph }, { u"Active"_s, &Palette::active },
            { u"Fill"_s, &Palette::fill } });
    auto* text = wells(u"Text"_s,
        { { u"Ink"_s, &Palette::ink }, { u"Field"_s, &Palette::field },
            { u"Selection"_s, &Palette::selection }, { u"Balloon"_s, &Palette::balloon } });
    auto* desktop = wells(u"Desktop"_s,
        { { u"Desk"_s, &Palette::desk }, { u"Current Desk"_s, &Palette::currentDesk },
            { u"Window"_s, &Palette::window }, { u"Lattice"_s, &Palette::lattice },
            { u"Chrome"_s, &Palette::chrome }, { u"Title"_s, &Palette::title } });
    auto* row = new Sections(m_editor.edited(), this);
    row->add(shelf);
    row->add(text);
    row->add(desktop, 1);
    return row;
}

Section* PalettePage::face()
{
    auto* section = new Section(u"Face"_s, m_editor.edited());
    section->body()->addWidget(m_strip);
    auto* rows = new Rows;
    rows->setFieldGrowthPolicy(QFormLayout::ExpandingFieldsGrow);
    section->body()->addLayout(rows);
    const std::pair<QString, double Palette::*> amounts[] {
        { u"Contrast:"_s, &Palette::contrast },
        { u"Chroma:"_s, &Palette::chroma },
    };
    for (const auto& [label, member] : amounts) {
        auto* slider = new QSlider(Qt::Horizontal, section);
        slider->setRange(0, mostAmount * amountSteps);
        connect(slider, &QSlider::valueChanged, this, [this, member](int step) {
            Palette palette = m_editor.edited();
            palette.*member = double(step) / amountSteps;
            palette.followFace();
            m_editor.edit(palette);
        });
        rows->add(label, slider);
        m_amounts.push_back({ member, slider });
    }
    return section;
}

Section* PalettePage::shades()
{
    auto* section = new Section(u"Shades"_s, m_editor.edited());
    auto* rows = new Rows;
    section->body()->addLayout(rows);
    const std::pair<QString, int Palette::*> amounts[] {
        { u"Edge:"_s, &Palette::edge },
        { u"Button:"_s, &Palette::button },
        { u"Bevel:"_s, &Palette::bevel },
    };
    for (const auto& [label, member] : amounts) {
        QSpinBox* box = addSpin(*rows, label, mostShade);
        connect(box, &QSpinBox::valueChanged, this, [this, member](int value) {
            Palette palette = m_editor.edited();
            palette.*member = value;
            m_editor.edit(palette);
        });
        m_shades.push_back({ member, box });
    }
    m_dim = addSpin(*rows, u"Dim:"_s, mostPercent);
    connect(m_dim, &QSpinBox::valueChanged, this, [this](int percent) {
        Palette palette = m_editor.edited();
        palette.dim = double(percent) / mostPercent;
        m_editor.edit(palette);
    });
    return section;
}

Section* PalettePage::wells(const QString& title, const Wells& named)
{
    auto* section = new Section(title, m_editor.edited());
    section->setInsets(wellLeft, 15, 13);
    section->body()->setSpacing(wellGap);
    for (const auto& [label, member] : named) {
        auto* well = new ColorWell(label, m_editor.edited(), section);
        connect(well, &ColorWell::colorChanged, this, [this, member](const QColor& color) {
            Palette palette = m_editor.edited();
            palette.*member = color;
            m_editor.edit(palette);
        });
        section->body()->addWidget(well);
        m_named.push_back({ member, well });
    }
    return section;
}

void PalettePage::refresh()
{
    const Palette& palette = m_editor.edited();
    m_strip->setColors(palette);
    for (const auto& [member, slider] : m_amounts) {
        const QSignalBlocker blocker(slider);
        slider->setValue(qRound((palette.*member) * amountSteps));
    }
    for (const auto& [member, box] : m_shades) {
        const QSignalBlocker blocker(box);
        box->setValue(palette.*member);
    }
    const QSignalBlocker blocker(m_dim);
    m_dim->setValue(qRound(palette.dim * mostPercent));
    for (const auto& [member, well] : m_named)
        well->setColor(palette.*member);
}

void PalettePage::chooseTone(int tone)
{
    if (m_selector) {
        m_selector->raise();
        m_selector->activateWindow();
        return;
    }
    m_strip->setCurrent(tone);
    const Palette before = m_editor.edited();
    m_selector = new ColorSelector(
        tone == 0 ? u"Face"_s : u"Tone %1"_s.arg(toneName(tone)), before.tone(tone), before, this);
    m_selector->setAttribute(Qt::WA_DeleteOnClose);
    connect(m_selector, &ColorSelector::colorChanged, this, [this, tone](const QColor& chosen) {
        Palette palette = m_editor.edited();
        if (tone == 0) {
            // Taken as picked: dividing the chroma out fails at 0 and can leave sRGB.
            palette.face = chosen;
            palette.chroma = 1;
        } else {
            palette.overrides[tone] = chosen;
        }
        if (tone == 0)
            palette.followFace();
        m_editor.edit(palette);
    });
    connect(m_selector, &QDialog::rejected, this, [this, tone, before] {
        Palette palette = m_editor.edited();
        restoreTone(palette, tone, before);
        m_editor.edit(palette);
    });
    m_selector->show();
}

void PalettePage::resetTone(int tone)
{
    Palette palette = m_editor.edited();
    palette.overrides.erase(tone);
    m_editor.edit(palette);
}
