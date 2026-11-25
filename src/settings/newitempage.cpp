#include "settings/newitempage.h"
#include "panel/config.h"
#include "panel/panel.h"
#include "widgets/catalog.h"

#include <QListWidget>
#include <QPixmap>
#include <QVBoxLayout>

using namespace Qt::StringLiterals;

NewItemPage::NewItemPage(const Panel& panel, const Config& config, QWidget* parent)
    : QWidget(parent)
{
    QStringList placed;
    for (const QString& key : panel.order())
        placed.append(config.typeOf(key));
    const QPixmap plug(u":/icons/plug.png"_s);
    auto* types = new QListWidget(this);
    types->setIconSize(plug.size());
    for (const QString& type : panel.catalog().fitting(u"side", panel.offered(), placed)) {
        auto* item = new QListWidgetItem(plug, panel.catalog().name(type), types);
        item->setData(Qt::UserRole, type);
    }
    auto* layout = new QVBoxLayout(this);
    layout->addWidget(types);

    connect(types, &QListWidget::itemClicked, this,
        [this](const QListWidgetItem* item) { emit chosen(item->data(Qt::UserRole).toString()); });
}
