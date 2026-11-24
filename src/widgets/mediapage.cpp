#include "widgets/media.h"
#include "widgets/mediaformat.h"

#include <QComboBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QMenu>
#include <QSpinBox>
#include <QToolButton>

using namespace Qt::StringLiterals;

QWidget* Media::settingsPage()
{
    auto* page = new QWidget;
    auto* source = new QComboBox(page);
    for (const auto& [label, key] : sources()) {
        source->addItem(label, key);
        if (key == m_settings.source)
            source->setCurrentIndex(source->count() - 1);
    }
    auto* height = new QSpinBox(page);
    height->setRange(smallestButton, largestButton);
    height->setValue(m_settings.buttonHeight);
    height->setSuffix(u" px"_s);
    auto* form = new QFormLayout(page);
    form->setFieldGrowthPolicy(QFormLayout::ExpandingFieldsGrow);
    form->addRow(u"Player"_s, source);
    form->addRow(u"Title"_s, formatField(&MediaSettings::title, &MediaSettings::titleSize, page));
    form->addRow(
        u"Subtitle"_s, formatField(&MediaSettings::subtitle, &MediaSettings::subtitleSize, page));
    form->addRow(u"Button height"_s, height);
    connect(source, &QComboBox::activated, this, [this, source] {
        MediaSettings settings = m_settings;
        settings.source = source->currentData().toString();
        setSettings(settings);
    });
    connect(height, &QSpinBox::valueChanged, this, [this](int value) {
        MediaSettings settings = m_settings;
        settings.buttonHeight = value;
        setSettings(settings);
    });
    return page;
}

QLayout* Media::formatField(
    QString MediaSettings::* format, int MediaSettings::* size, QWidget* page)
{
    auto* edit = new QLineEdit(m_settings.*format, page);
    auto* insert = new QToolButton(page);
    insert->setIcon(QIcon::fromTheme(u"list-add"_s));
    insert->setToolTip(u"Insert"_s);
    insert->setPopupMode(QToolButton::InstantPopup);
    auto* tokens = new QMenu(insert);
    for (const QString& field : mediaFields()) {
        const QString token = u'%' + field + u'%';
        tokens->addAction(token, edit, [edit, token] { edit->insert(token); });
    }
    insert->setMenu(tokens);
    auto* points = new QSpinBox(page);
    points->setToolTip(u"Size"_s);
    points->setRange(smallestText, largestText);
    points->setValue(m_settings.*size);
    points->setSuffix(u" pt"_s);
    auto* row = new QHBoxLayout;
    row->addWidget(edit);
    row->addWidget(insert);
    row->addWidget(points);
    connect(edit, &QLineEdit::textChanged, this, [this, format](const QString& text) {
        MediaSettings settings = m_settings;
        settings.*format = text;
        setSettings(settings);
    });
    connect(points, &QSpinBox::valueChanged, this, [this, size](int value) {
        MediaSettings settings = m_settings;
        settings.*size = value;
        setSettings(settings);
    });
    return row;
}
