#include "settings/layoutpage.h"
#include "panel/config.h"
#include "panel/panel.h"

#include <QFormLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QRadioButton>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QVBoxLayout>

#include <utility>

using namespace Qt::StringLiterals;

LayoutPage::LayoutPage(Panel& panel, Config& config, QString configPath, QWidget* parent)
    : QWidget(parent)
    , m_panel(panel)
    , m_config(config)
    , m_configPath(std::move(configPath))
    , m_left(new QRadioButton(u"Left"_s, this))
    , m_right(new QRadioButton(u"Right"_s, this))
    , m_width(new QSpinBox(this))
    , m_spacing(new QSpinBox(this))
    , m_edit(new QPushButton(u"Edit widgets"_s, this))
{
    auto* sides = new QHBoxLayout;
    sides->addWidget(m_left);
    sides->addWidget(m_right);
    sides->addStretch();
    m_width->setRange(narrowestPanel, widestPanel);
    m_width->setSuffix(u" px"_s);
    m_width->setKeyboardTracking(false);
    m_spacing->setRange(0, tallestSpacing);
    m_spacing->setSuffix(u" px"_s);
    m_spacing->setKeyboardTracking(false);
    auto* form = new QFormLayout;
    form->setFieldGrowthPolicy(QFormLayout::FieldsStayAtSizeHint);
    form->addRow(u"Side"_s, sides);
    form->addRow(u"Width"_s, m_width);
    form->addRow(u"Spacing"_s, m_spacing);

    m_edit->setCheckable(true);
    auto* layout = new QVBoxLayout(this);
    layout->addLayout(form);
    layout->addStretch(1);
    layout->addWidget(m_edit);

    connect(m_left, &QRadioButton::toggled, this, [this](bool on) {
        if (on)
            setSide(Qt::LeftEdge);
    });
    connect(m_right, &QRadioButton::toggled, this, [this](bool on) {
        if (on)
            setSide(Qt::RightEdge);
    });
    connect(m_width, &QSpinBox::valueChanged, this, [this](int width) {
        m_config.width = width;
        m_panel.setWidth(width);
        save();
    });
    connect(m_spacing, &QSpinBox::valueChanged, this, [this](int spacing) {
        m_config.spacing = spacing;
        m_panel.setSpacing(spacing);
        save();
    });
    connect(m_edit, &QPushButton::toggled, &m_panel, &Panel::setEditing);
    // A config read again from disk arranges the panel anew, with its width and spacing.
    connect(&m_panel, &Panel::widgetsChanged, this, &LayoutPage::refresh);
    connect(&m_panel, &Panel::widthDragged, this, &LayoutPage::refresh);
    connect(&m_panel, &Panel::sideSwitched, this, &LayoutPage::refresh);
    connect(&m_panel, &Panel::editingChanged, this, &LayoutPage::refresh);
    refresh();
}

void LayoutPage::refresh()
{
    const QSignalBlocker blockers[] { QSignalBlocker(m_left), QSignalBlocker(m_right),
        QSignalBlocker(m_width), QSignalBlocker(m_spacing), QSignalBlocker(m_edit) };
    m_left->setChecked(m_panel.side() == Qt::LeftEdge);
    m_right->setChecked(m_panel.side() == Qt::RightEdge);
    m_width->setValue(m_panel.width());
    m_spacing->setValue(m_config.spacing);
    m_edit->setChecked(m_panel.editing());
}

void LayoutPage::setSide(Qt::Edge side)
{
    m_config.side = side;
    m_panel.setSide(side);
    save();
    emit sideChanged();
}

void LayoutPage::save() { saveConfig(m_config, m_configPath); }
