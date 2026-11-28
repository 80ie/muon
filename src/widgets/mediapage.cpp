#include "sdk/fontgroup.h"
#include "sdk/section.h"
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
#include <QVBoxLayout>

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
    auto* options = new Section(u"Display Options"_s, m_palette);
    auto* rows = new Rows;
    options->body()->addLayout(rows);
    rows->setFieldGrowthPolicy(QFormLayout::ExpandingFieldsGrow);
    auto* source = new QComboBox(options);
    for (const auto& [label, key] : sources()) {
        source->addItem(label, key);
        if (key == m_settings.source)
            source->setCurrentIndex(source->count() - 1);
    }
    const auto share = [this, options](int MediaSettings::* member, int least, int most) {
        auto* spin = new QSpinBox(options);
        spin->setRange(least, most);
        spin->setValue(m_settings.*member);
        spin->setSuffix(u" %"_s);
        connect(spin, &QSpinBox::valueChanged, this, [this, member](int value) {
            MediaSettings settings = m_settings;
            settings.*member = value;
            setSettings(settings);
        });
        return spin;
    };
    auto* trackbar = new QCheckBox(u"Trackbar"_s, options);
    trackbar->setChecked(m_settings.trackbar);
    auto* alignment = new QComboBox(options);
    alignment->addItems({ u"Left"_s, u"Center"_s, u"Right"_s });
    alignment->setCurrentIndex(int(m_settings.alignment));
    rows->add(u"Player:"_s, source);
    rows->add(u"Title:"_s, formatField(&MediaSettings::title, options));
    rows->add(u"Subtitle:"_s, formatField(&MediaSettings::subtitle, options));
    rows->add(u"Alignment:"_s, alignment);
    rows->add(u"Button height:"_s,
        share(&MediaSettings::buttonHeightShare, leastButtonHeight, mostButtonHeight));
    rows->add(u"Button width:"_s,
        share(&MediaSettings::buttonWidthShare, leastButtonWidth, mostButtonWidth));
    rows->add(trackbar);
    auto* font = new FontGroup(m_palette);
    font->setBase(workspaceFont());
    font->setParts(m_settings.font);
    font->setPreview(preview(lines()[0], m_settings.title));
    auto* column = new QVBoxLayout(page);
    column->setContentsMargins(0, 0, 0, 0);
    column->setSpacing(0);
    column->addWidget(options);
    column->addWidget(font);
    column->addStretch(1);
    connect(source, &QComboBox::activated, this, [this, source] {
        MediaSettings settings = m_settings;
        settings.source = source->currentData().toString();
        setSettings(settings);
    });
    connect(alignment, &QComboBox::activated, this, [this](int index) {
        MediaSettings settings = m_settings;
        settings.alignment = MediaAlignment(index);
        setSettings(settings);
    });
    connect(trackbar, &QCheckBox::toggled, this, [this](bool on) {
        MediaSettings settings = m_settings;
        settings.trackbar = on;
        setSettings(settings);
    });
    connect(font, &FontGroup::chosen, this, [this](const paint::FontParts& parts) {
        MediaSettings settings = m_settings;
        settings.font = parts;
        setSettings(settings);
    });
    connect(this, &ShelfWidget::workspaceFontChanged, font, &FontGroup::setBase);
    return page;
}

QWidget* Media::formatField(QString MediaSettings::* format, QWidget* parent)
{
    auto* field = new QWidget(parent);
    auto* edit = new QLineEdit(m_settings.*format, field);
    edit->setMinimumHeight(controlHeight);
    auto* insert = new QToolButton(field);
    insert->setIcon(QIcon::fromTheme(u"list-add"_s));
    insert->setToolTip(u"Insert"_s);
    insert->setPopupMode(QToolButton::InstantPopup);
    insert->setMenu(insertMenu(edit, insert));
    auto* row = new QHBoxLayout(field);
    row->setContentsMargins(0, 0, 0, 0);
    row->addWidget(edit);
    row->addWidget(insert);
    connect(edit, &QLineEdit::textChanged, this, [this, format](const QString& text) {
        MediaSettings settings = m_settings;
        settings.*format = text;
        setSettings(settings);
    });
    return field;
}
