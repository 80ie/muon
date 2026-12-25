#include "settings/itempage.h"
#include "panel/shelves.h"
#include "sdk/section.h"
#include "settings/itemheader.h"
#include "settings/pagefooter.h"
#include "widgets/catalog.h"

#include <QCheckBox>
#include <QLineEdit>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QVBoxLayout>

#include <utility>

using namespace Qt::StringLiterals;

ItemPage::ItemPage(Shelves& shelves, Panel& panel, QString key, QWidget* own,
    const Palette& palette, QWidget* parent)
    : QWidget(parent)
    , m_shelves(shelves)
    , m_panel(panel)
    , m_key(std::move(key))
{
    const QString type = shelves.config().typeOf(m_key);
    const Catalog& catalog = panel.catalog();
    auto* header = new ItemHeader(palette, panel.name(m_key), catalog.name(type),
        catalog.icon(type), catalog.description(type), this);
    const bool plain = type == u"separator"_s && !hasSections(own);
    header->setDivided(plain);
    m_name = header->name();

    auto* footer = new PageFooter(palette, this);
    QPushButton* remove = footer->add(u"Remove"_s);

    auto* body = new QVBoxLayout;
    body->setContentsMargins(plain ? plainMargins : QMargins());
    if (own)
        body->addWidget(own);
    if (type != u"separator"_s)
        body->addWidget(layoutSection(palette));
    if (!own)
        body->addStretch();
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(header);
    layout->addLayout(body, 1);
    layout->addWidget(footer);

    connect(m_name, &QLineEdit::textEdited, this, &ItemPage::rename);
    connect(m_name, &QLineEdit::editingFinished, this,
        [this] { m_name->setText(m_panel.name(m_key)); });
    connect(remove, &QPushButton::clicked, this, [this] { m_panel.remove(m_key); });
}

Section* ItemPage::layoutSection(const Palette& palette)
{
    auto* section = new Section(u"Layout"_s, palette);
    auto* rows = new Rows;
    section->body()->addLayout(rows);
    auto* padding = new QSpinBox(section);
    padding->setRange(0, tallestSpacing);
    padding->setAlignment(Qt::AlignRight);
    padding->setFixedWidth(spinWidth);
    padding->setKeyboardTracking(false);
    padding->setValue(m_shelves.config().padding(m_key));
    rows->add(u"Padding:"_s, padding);
    connect(padding, &QSpinBox::valueChanged, this, [this](int value) {
        m_shelves.config().setPadding(m_key, value);
        m_panel.setPadding(m_key, value);
        m_shelves.save();
    });
    auto* titlebar = new QCheckBox(u"Titlebar"_s, section);
    titlebar->setChecked(m_shelves.config().titlebar(m_key));
    auto* collapsed = new QCheckBox(u"Collapsed"_s, section);
    collapsed->setChecked(m_shelves.config().collapsed(m_key));
    collapsed->setEnabled(titlebar->isChecked());
    rows->add(titlebar);
    rows->add(collapsed);
    connect(titlebar, &QCheckBox::toggled, this, [this, collapsed](bool on) {
        collapsed->setEnabled(on);
        if (!on)
            collapsed->setChecked(false);
        m_shelves.config().setTitlebar(m_key, on);
        m_panel.setTitlebar(m_key, on);
        m_shelves.save();
    });
    connect(collapsed, &QCheckBox::toggled, this, [this](bool shut) {
        m_shelves.config().setCollapsed(m_key, shut);
        m_panel.setCollapsed(m_key, shut);
        m_shelves.save();
    });
    // A click on the shelf's titlebar.
    connect(&m_panel, &Panel::collapsedChanged, collapsed,
        [this, collapsed](const QString& id, bool shut) {
            if (id != m_key)
                return;
            const QSignalBlocker blocker(collapsed);
            collapsed->setChecked(shut);
        });
    return section;
}

// Clearing the field, or typing the type's name, stores no name.
void ItemPage::rename(const QString& text)
{
    const QString name = text.trimmed();
    Config& config = m_shelves.config();
    const bool typesOwn = name == m_panel.catalog().name(config.typeOf(m_key));
    config.setName(m_key, typesOwn ? QString() : name);
    m_shelves.save();
    m_panel.retitle(m_key);
}
