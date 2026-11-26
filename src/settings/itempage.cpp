#include "settings/itempage.h"
#include "paint/bevel.h"
#include "palette/palette.h"
#include "panel/config.h"
#include "panel/panel.h"
#include "sdk/section.h"
#include "settings/itemheader.h"
#include "widgets/catalog.h"

#include <QHBoxLayout>
#include <QLineEdit>
#include <QPainter>
#include <QPushButton>
#include <QVBoxLayout>

#include <utility>

using namespace Qt::StringLiterals;

namespace {

// Photon's sizes, in its pixels.
constexpr int ruleHeight = 2;
constexpr int ruleToRemove = 5;
constexpr QSize removeSize(60, 25);
constexpr int removeRight = 2;
constexpr int removeBottom = 4;
// Round a page that has no section strips of its own.
constexpr QMargins plainMargins(7, 5, 4, 0);

bool hasSections(const QWidget* page)
{
    return dynamic_cast<const Section*>(page) || dynamic_cast<const Sections*>(page);
}

} // namespace

ItemPage::ItemPage(Panel& panel, Config& config, QString configPath, QString key, QWidget* own,
    const Palette& palette, QWidget* parent)
    : QWidget(parent)
    , m_panel(panel)
    , m_config(config)
    , m_configPath(std::move(configPath))
    , m_key(std::move(key))
    , m_palette(palette)
    , m_footer(new QWidget(this))
{
    const QString type = config.typeOf(m_key);
    const Catalog& catalog = panel.catalog();
    auto* header = new ItemHeader(palette, panel.name(m_key), catalog.name(type),
        catalog.icon(type), catalog.description(type), this);
    header->setDivided(!hasSections(own));
    m_name = header->name();

    auto* remove = new QPushButton(u"Remove"_s, m_footer);
    remove->setFixedSize(removeSize);
    auto* bottom = new QHBoxLayout(m_footer);
    bottom->setContentsMargins(0, ruleHeight + ruleToRemove, removeRight, removeBottom);
    bottom->addStretch();
    bottom->addWidget(remove);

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
    layout->addWidget(m_footer);

    connect(m_name, &QLineEdit::textEdited, this, &ItemPage::rename);
    connect(m_name, &QLineEdit::editingFinished, this,
        [this] { m_name->setText(m_panel.name(m_key)); });
    connect(remove, &QPushButton::clicked, this, [this] { m_panel.remove(m_key); });
}

void ItemPage::paintEvent(QPaintEvent*)
{
    QPainter p(this);
    paint::divider(p, QRect(0, m_footer->y(), width(), ruleHeight), m_palette, Qt::Horizontal);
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
