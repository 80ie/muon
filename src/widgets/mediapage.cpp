#include "sdk/fontgroup.h"
#include "widgets/media.h"
#include "widgets/mediaformat.h"

#include <QCheckBox>
#include <QComboBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QMenu>
#include <QSpinBox>
#include <QToolButton>

using namespace Qt::StringLiterals;

namespace {

void wrap(QLineEdit* edit, const QString& tag)
{
    const QString open = u'<' + tag + u'>';
    const QString close = u"</"_s + tag + u'>';
    const QString selected = edit->selectedText();
    edit->insert(open + selected + close);
    if (selected.isEmpty())
        edit->setCursorPosition(edit->cursorPosition() - close.size());
}

// What a field shows, or its format when that is nothing.
QString preview(const std::vector<Run>& runs, const QString& format)
{
    QString text;
    for (const Run& run : runs)
        text += run.text;
    return text.isEmpty() ? format : text;
}

QMenu* insertMenu(QLineEdit* edit, QWidget* parent)
{
    auto* menu = new QMenu(parent);
    for (const QString& field : mediaFields()) {
        const QString token = u'%' + field + u'%';
        menu->addAction(token, edit, [edit, token] { edit->insert(token); });
    }
    menu->addSeparator();
    QFont bold;
    bold.setBold(true);
    menu->addAction(u"Bold"_s, edit, [edit] { wrap(edit, u"b"_s); })->setFont(bold);
    QFont italic;
    italic.setItalic(true);
    menu->addAction(u"Italic"_s, edit, [edit] { wrap(edit, u"i"_s); })->setFont(italic);
    return menu;
}

} // namespace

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
    auto* trackbar = new QCheckBox(page);
    trackbar->setChecked(m_settings.trackbar);
    form->addRow(u"Title"_s, formatField(&MediaSettings::title, page));
    form->addRow(u"Subtitle"_s, formatField(&MediaSettings::subtitle, page));
    form->addRow(u"Button height"_s, height);
    form->addRow(u"Trackbar"_s, trackbar);
    auto* font = new FontGroup(u"Media font"_s, page);
    font->setChoice(m_settings.font);
    font->setPreview(preview(lines()[0], m_settings.title));
    form->addRow(font);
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
    connect(trackbar, &QCheckBox::toggled, this, [this](bool on) {
        MediaSettings settings = m_settings;
        settings.trackbar = on;
        setSettings(settings);
    });
    connect(font, &FontGroup::chosen, this, [this](const paint::FontChoice& choice) {
        MediaSettings settings = m_settings;
        settings.font = choice;
        setSettings(settings);
    });
    return page;
}

QLayout* Media::formatField(QString MediaSettings::* format, QWidget* page)
{
    auto* edit = new QLineEdit(m_settings.*format, page);
    auto* insert = new QToolButton(page);
    insert->setIcon(QIcon::fromTheme(u"list-add"_s));
    insert->setToolTip(u"Insert"_s);
    insert->setPopupMode(QToolButton::InstantPopup);
    insert->setMenu(insertMenu(edit, insert));
    auto* row = new QHBoxLayout;
    row->addWidget(edit);
    row->addWidget(insert);
    connect(edit, &QLineEdit::textChanged, this, [this, format](const QString& text) {
        MediaSettings settings = m_settings;
        settings.*format = text;
        setSettings(settings);
    });
    return row;
}
