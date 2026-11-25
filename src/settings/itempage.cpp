#include "settings/itempage.h"
#include "panel/config.h"
#include "panel/panel.h"
#include "widgets/catalog.h"

#include <QCheckBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPixmap>
#include <QPushButton>
#include <QSignalBlocker>
#include <QVBoxLayout>

#include <utility>

using namespace Qt::StringLiterals;

namespace {

constexpr int iconCell = 32;

} // namespace

ItemPage::ItemPage(
    Panel& panel, Config& config, QString configPath, QString key, QWidget* own, QWidget* parent)
    : QWidget(parent)
    , m_panel(panel)
    , m_config(config)
    , m_configPath(std::move(configPath))
    , m_key(std::move(key))
    , m_name(new QLineEdit(panel.name(m_key), this))
    , m_window(new QCheckBox(u"Window"_s, this))
{
    const QString type = config.typeOf(m_key);
    auto* icon = new QLabel(this);
    icon->setFixedSize(iconCell, iconCell);
    icon->setAlignment(Qt::AlignCenter);
    icon->setPixmap(QPixmap(u":/icons/plug.png"_s));
    auto* description = new QLabel(panel.catalog().description(type), this);
    description->setWordWrap(true);
    m_window->setEnabled(panel.widget(m_key) != nullptr);

    auto* names = new QHBoxLayout;
    names->addWidget(new QLabel(u"Name"_s, this));
    names->addWidget(m_name, 1);
    names->addWidget(new QLabel(u"Type: "_s + panel.catalog().name(type), this));
    auto* about = new QHBoxLayout;
    about->addWidget(icon);
    about->addWidget(description, 1);
    auto* layout = new QVBoxLayout(this);
    layout->addLayout(names);
    layout->addLayout(about);
    layout->addWidget(m_window);
    if (own)
        layout->addWidget(own, 1);
    else
        layout->addStretch(1);
    auto* remove = new QPushButton(u"Remove"_s, this);
    layout->addWidget(remove, 0, Qt::AlignRight);

    connect(m_name, &QLineEdit::textEdited, this, &ItemPage::rename);
    connect(m_name, &QLineEdit::editingFinished, this,
        [this] { m_name->setText(m_panel.name(m_key)); });
    connect(m_window, &QCheckBox::toggled, this, [this](bool out) {
        if (out)
            m_panel.popOut(m_key);
        else
            m_panel.dock(m_key);
    });
    connect(remove, &QPushButton::clicked, this, [this] { m_panel.remove(m_key); });
    connect(&m_panel, &Panel::arranged, this, &ItemPage::refresh);
    refresh();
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

void ItemPage::refresh()
{
    const QSignalBlocker blocker(m_window);
    m_window->setChecked(m_panel.poppedOut().contains(m_key));
}
