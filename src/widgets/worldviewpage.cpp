#include "sdk/section.h"
#include "widgets/worldview.h"

#include <QButtonGroup>
#include <QCheckBox>
#include <QComboBox>
#include <QLabel>
#include <QRadioButton>
#include <QSpinBox>
#include <QVBoxLayout>

#include <array>
#include <optional>
#include <utility>

using namespace Qt::StringLiterals;

QWidget* WorldView::settingsPage()
{
    auto* page = new Body;
    auto* pager = new QCheckBox(u"Pager"_s, page);
    pager->setChecked(m_settings.pager);
    auto* desks = new QComboBox(page);
    desks->addItems({ u"All"_s, u"Current"_s });
    desks->setCurrentIndex(m_settings.currentDesk ? 1 : 0);
    auto* height = new QSpinBox(page);
    height->setRange(0, 400);
    height->setSingleStep(5);
    height->setSuffix(u" %"_s);
    height->setSpecialValueText(u"Screen"_s);
    height->setToolTip(u"Percent of the desk's width"_s);
    height->setValue(m_settings.deskHeight.value_or(0));
    auto* icons = new QCheckBox(u"Icons"_s, page);
    icons->setChecked(m_settings.icons);
    auto* frames = new QWidget(page);
    auto* column = new QVBoxLayout(frames);
    column->setContentsMargins(0, 0, 0, 0);
    column->addWidget(new QLabel(u"Window frames:"_s, frames));
    auto* group = new QButtonGroup(frames);
    const std::array<std::pair<QString, WorldFrames>, 3> modes {
        { { u"Always"_s, WorldFrames::Always }, { u"Never"_s, WorldFrames::Never },
            { u"By size"_s, WorldFrames::BySize } }
    };
    for (const auto& [text, mode] : modes) {
        auto* radio = new QRadioButton(text, frames);
        radio->setChecked(mode == m_settings.frames);
        group->addButton(radio, int(mode));
        column->addWidget(radio);
    }
    Rows* rows = page->rows();
    rows->add(pager);
    rows->setRowVisible(pager, canHavePager());
    rows->add(icons);
    rows->add(u"Desks:"_s, desks);
    rows->add(u"Desk height:"_s, height);
    rows->addRow(frames);
    const auto showPagerRows = [rows, desks, height, frames](bool shown) {
        rows->setRowVisible(desks, shown);
        rows->setRowVisible(height, shown);
        rows->setRowVisible(frames, !shown);
    };
    showPagerRows(m_settings.pager);
    connect(pager, &QCheckBox::toggled, this, [this, showPagerRows](bool checked) {
        WorldViewSettings settings = m_settings;
        settings.pager = checked;
        setSettings(settings);
        showPagerRows(checked);
    });
    connect(icons, &QCheckBox::toggled, this, [this](bool checked) {
        WorldViewSettings settings = m_settings;
        settings.icons = checked;
        setSettings(settings);
    });
    connect(group, &QButtonGroup::idClicked, this, [this](int mode) {
        WorldViewSettings settings = m_settings;
        settings.frames = WorldFrames(mode);
        setSettings(settings);
    });
    connect(desks, &QComboBox::currentIndexChanged, this, [this](int index) {
        WorldViewSettings settings = m_settings;
        settings.currentDesk = index == 1;
        setSettings(settings);
    });
    connect(height, &QSpinBox::valueChanged, this, [this](int value) {
        WorldViewSettings settings = m_settings;
        settings.deskHeight = value > 0 ? std::optional(value) : std::nullopt;
        setSettings(settings);
    });
    return page;
}
