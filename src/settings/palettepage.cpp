#include "settings/palettepage.h"
#include "palette/palette.h"
#include "settings/paletteeditor.h"
#include "settings/rampstrip.h"

#include <QColorDialog>
#include <QComboBox>
#include <QFormLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QLabel>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSlider>
#include <QSpinBox>
#include <QVBoxLayout>

using namespace Qt::StringLiterals;

namespace {

// Slider steps per unit of an amount, and the most an amount reaches.
constexpr int amountSteps = 100;
constexpr int mostAmount = 2;
constexpr QSize swatchSize(32, 16);

QPixmap swatch(const QColor& color)
{
    QPixmap picture(swatchSize);
    picture.fill(color);
    return picture;
}

} // namespace

PalettePage::PalettePage(PaletteEditor& editor, QWidget* parent)
    : QWidget(parent)
    , m_editor(editor)
    , m_strip(new RampStrip(this))
    , m_reset(new QPushButton(u"Reset"_s, this))
{
    auto* ramp = new QGroupBox(u"Ramp"_s, this);
    auto* rampLayout = new QVBoxLayout(ramp);
    rampLayout->addWidget(m_strip);
    auto* tools = new QHBoxLayout;
    tools->addStretch();
    tools->addWidget(m_reset);
    rampLayout->addLayout(tools);
    auto* sliders = new QGridLayout;
    sliders->setColumnStretch(1, 1);
    rampLayout->addLayout(sliders);
    const std::pair<QString, double Palette::*> amounts[] {
        { u"Contrast"_s, &Palette::contrast },
        { u"Chroma"_s, &Palette::chroma },
    };
    for (const auto& [label, member] : amounts) {
        const AmountSlider amount = addAmount(member, mostAmount);
        const int row = sliders->rowCount();
        sliders->addWidget(new QLabel(label, this), row, 0);
        sliders->addWidget(amount.slider, row, 1);
        sliders->addWidget(amount.value, row, 2);
    }

    auto* named = new QGroupBox(u"Named colors"_s, this);
    auto* form = new QFormLayout(named);
    form->setFieldGrowthPolicy(QFormLayout::FieldsStayAtSizeHint);
    addNamed(*form, u"Ink"_s, &Palette::ink);
    auto* dim = new QHBoxLayout;
    dim->addWidget(derivedSwatch(&Palette::dimInk));
    const AmountSlider amount = addAmount(&Palette::dim, 1);
    dim->addWidget(amount.slider);
    dim->addWidget(amount.value);
    form->addRow(u"Dim ink"_s, dim);
    addNamed(*form, u"Fill"_s, &Palette::fill);
    addNamed(*form, u"Selection"_s, &Palette::selection);
    form->addRow(u"Selection ink"_s, derivedSwatch(&Palette::selectionInk));
    addNamed(*form, u"Chrome"_s, &Palette::chrome);

    auto* left = new QVBoxLayout;
    left->addWidget(buttonTones());
    left->addWidget(shades());
    left->addWidget(named);
    left->addStretch();
    auto* right = new QVBoxLayout;
    right->addWidget(bases());
    right->addStretch();
    auto* columns = new QHBoxLayout;
    columns->addLayout(left);
    columns->addLayout(right);
    auto* layout = new QVBoxLayout(this);
    layout->addWidget(ramp);
    layout->addLayout(columns);
    layout->addStretch();

    connect(m_strip, &RampStrip::clicked, this, &PalettePage::chooseTone);
    connect(m_strip, &RampStrip::resetRequested, this, &PalettePage::resetTone);
    connect(m_reset, &QPushButton::clicked, this, [this] {
        if (m_current)
            resetTone(*m_current);
    });
    connect(&m_editor, &PaletteEditor::changed, this, &PalettePage::refresh);
    refresh();
}

void PalettePage::addNamed(QFormLayout& form, const QString& label, QColor Palette::* member)
{
    auto* button = new QPushButton(this);
    button->setIconSize(swatchSize);
    connect(button, &QPushButton::clicked, this, [this, label, member] {
        pick(label, m_editor.edited().*member, [member](Palette palette, const QColor& chosen) {
            palette.*member = chosen;
            return palette;
        });
    });
    form.addRow(label, button);
    m_named.push_back({ member, button });
}

QLabel* PalettePage::derivedSwatch(QColor (Palette::*color)() const)
{
    auto* label = new QLabel(this);
    m_derived.push_back({ color, label });
    return label;
}

PalettePage::AmountSlider PalettePage::addAmount(double Palette::* member, int most)
{
    auto* slider = new QSlider(Qt::Horizontal, this);
    slider->setRange(0, most * amountSteps);
    connect(slider, &QSlider::valueChanged, this, [this, member](int step) {
        Palette palette = m_editor.edited();
        palette.*member = double(step) / amountSteps;
        m_editor.edit(palette);
    });
    m_amounts.push_back({ member, slider, new QLabel(this) });
    return m_amounts.back();
}

QGroupBox* PalettePage::buttonTones()
{
    auto* group = new QGroupBox(u"Buttons"_s, this);
    auto* form = new QFormLayout(group);
    form->setFieldGrowthPolicy(QFormLayout::FieldsStayAtSizeHint);
    const std::pair<QString, int Palette::*> rows[] {
        { u"Top"_s, &Palette::buttonTop },
        { u"Bottom"_s, &Palette::buttonBottom },
    };
    for (const auto& [label, member] : rows) {
        auto* box = new QComboBox(group);
        box->setIconSize(swatchSize);
        for (int tone = lightestTone; tone >= darkestTone; --tone)
            box->addItem(toneName(tone), tone);
        connect(box, &QComboBox::currentIndexChanged, this, [this, box, member] {
            Palette palette = m_editor.edited();
            palette.*member = box->currentData().toInt();
            m_editor.edit(palette);
        });
        form->addRow(label, box);
        m_tones.push_back({ member, box });
    }
    return group;
}

QGroupBox* PalettePage::bases()
{
    auto* group = new QGroupBox(u"Bases"_s, this);
    auto* form = new QFormLayout(group);
    form->setFieldGrowthPolicy(QFormLayout::FieldsStayAtSizeHint);
    const std::pair<QString, QColor Palette::*> rows[] {
        { u"Sunk"_s, &Palette::sunk },
        { u"Outline"_s, &Palette::outline },
        { u"Glyph"_s, &Palette::glyph },
        { u"Field"_s, &Palette::field },
        { u"Active"_s, &Palette::active },
        { u"Balloon"_s, &Palette::balloon },
        { u"Desk"_s, &Palette::desk },
        { u"Current desk"_s, &Palette::currentDesk },
        { u"Window"_s, &Palette::window },
        { u"Lattice"_s, &Palette::lattice },
    };
    for (const auto& [label, member] : rows)
        addNamed(*form, label, member);
    return group;
}

QGroupBox* PalettePage::shades()
{
    auto* group = new QGroupBox(u"Shades"_s, this);
    auto* form = new QFormLayout(group);
    form->setFieldGrowthPolicy(QFormLayout::FieldsStayAtSizeHint);
    const std::pair<QString, int Palette::*> rows[] {
        { u"Edge"_s, &Palette::edge },
        { u"Button"_s, &Palette::button },
        { u"Bevel"_s, &Palette::bevel },
    };
    for (const auto& [label, member] : rows) {
        auto* box = new QSpinBox(group);
        box->setRange(0, mostShade);
        connect(box, &QSpinBox::valueChanged, this, [this, member](int value) {
            Palette palette = m_editor.edited();
            palette.*member = value;
            m_editor.edit(palette);
        });
        form->addRow(label, box);
        m_shades.push_back({ member, box });
    }
    return group;
}

void PalettePage::refresh()
{
    const Palette& palette = m_editor.edited();
    m_strip->setColors(palette);
    for (const auto& [member, slider, value] : m_amounts) {
        const QSignalBlocker blocker(slider);
        slider->setValue(qRound((palette.*member) * amountSteps));
        value->setText(QString::number(palette.*member, 'f', 2));
    }
    for (const auto& [member, box] : m_tones) {
        const QSignalBlocker blocker(box);
        box->setCurrentIndex(box->findData(palette.*member));
        for (int i = 0; i < box->count(); ++i)
            box->setItemIcon(i, swatch(palette.tone(box->itemData(i).toInt())));
    }
    for (const auto& [member, box] : m_shades) {
        const QSignalBlocker blocker(box);
        box->setValue(palette.*member);
    }
    for (const auto& [member, button] : m_named)
        button->setIcon(swatch(palette.*member));
    for (const auto& [color, label] : m_derived)
        label->setPixmap(swatch((palette.*color)()));
    const bool overridden = m_current && palette.overrides.contains(*m_current);
    m_reset->setEnabled(overridden);
}

void PalettePage::pick(const QString& title, const QColor& initial, const Change& change)
{
    auto* dialog = new QColorDialog(this);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    // A native dialog may not report the colors it passes through. The color goes in after the
    // option, which resets it.
    dialog->setOption(QColorDialog::DontUseNativeDialog);
    dialog->setCurrentColor(initial);
    dialog->setWindowTitle(title);
    const Palette before = m_editor.edited();
    connect(dialog, &QColorDialog::currentColorChanged, this,
        [this, before, change](const QColor& color) { m_editor.edit(change(before, color)); });
    connect(dialog, &QDialog::rejected, this, [this, before] { m_editor.edit(before); });
    dialog->open();
}

void PalettePage::chooseTone(int tone)
{
    m_current = tone;
    m_strip->setCurrent(tone);
    refresh();
    pick(tone == 0 ? u"Face"_s : u"Tone %1"_s.arg(toneName(tone)), m_editor.edited().tone(tone),
        [tone](Palette palette, const QColor& chosen) {
            if (tone == 0) {
                // Taken as picked: dividing the chroma out fails at 0 and can leave sRGB.
                palette.face = chosen;
                palette.chroma = 1;
            } else {
                palette.overrides[tone] = chosen;
            }
            return palette;
        });
}

void PalettePage::resetTone(int tone)
{
    Palette palette = m_editor.edited();
    palette.overrides.erase(tone);
    m_editor.edit(palette);
}
