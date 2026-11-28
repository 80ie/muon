#include "settings/itempage.h"
#include "panel/config.h"
#include "panel/panel.h"
#include "sdk/section.h"
#include "settings/itemheader.h"
#include "settings/pagefooter.h"
#include "widgets/catalog.h"

#include <QLineEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>

#include <utility>

using namespace Qt::StringLiterals;

ItemPage::ItemPage(Panel& panel, Config& config, QString configPath, QString key, QWidget* own,
    const Palette& palette, QWidget* parent)
    : QWidget(parent)
    , m_panel(panel)
    , m_config(config)
    , m_configPath(std::move(configPath))
    , m_key(std::move(key))
{
    const QString type = config.typeOf(m_key);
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
    if (type != u"separator"_s) {
        auto* section = new Section(u"Layout"_s, palette);
        auto* rows = new Rows;
        section->body()->addLayout(rows);
        auto* padding = new QSpinBox(section);
        padding->setRange(0, tallestSpacing);
        padding->setAlignment(Qt::AlignRight);
        padding->setFixedWidth(spinWidth);
        padding->setKeyboardTracking(false);
        padding->setValue(config.padding(m_key));
        rows->add(u"Padding:"_s, padding);
        body->addWidget(section);
        connect(padding, &QSpinBox::valueChanged, this, [this](int value) {
            m_config.setPadding(m_key, value);
            m_panel.setPadding(m_key, value);
            saveConfig(m_config, m_configPath);
        });
    }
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

// Clearing the field, or typing the type's name, stores no name.
void ItemPage::rename(const QString& text)
{
    const QString name = text.trimmed();
    const bool typesOwn = name == m_panel.catalog().name(m_config.typeOf(m_key));
    m_config.setName(m_key, typesOwn ? QString() : name);
    saveConfig(m_config, m_configPath);
    m_panel.retitle(m_key);
}
