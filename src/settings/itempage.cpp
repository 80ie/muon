#include "settings/itempage.h"
#include "panel/config.h"
#include "panel/panel.h"
#include "settings/itemheader.h"
#include "settings/pagefooter.h"
#include "widgets/catalog.h"

#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

#include <utility>

using namespace Qt::StringLiterals;

namespace {

// Round a page that has no section strips of its own.
constexpr QMargins plainMargins(7, 5, 4, 0);

} // namespace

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
    header->setDivided(!hasSections(own));
    m_name = header->name();

    auto* footer = new PageFooter(palette, this);
    QPushButton* remove = footer->add(u"Remove"_s);

    auto* body = new QVBoxLayout;
    body->setContentsMargins(hasSections(own) ? QMargins() : plainMargins);
    if (own)
        body->addWidget(own);
    else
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
