#include "sdk/itemplugin.h"
#include "widgets/separator.h"

#include <QObject>

class SeparatorPlugin : public QObject, public ItemPlugin {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID "jian.Item/1" FILE "separator.json")
    Q_INTERFACES(ItemPlugin)

public:
    QString unavailable(const Services&) const override { return { }; }

    ShelfWidget* create(const ItemContext& context) const override
    {
        return new Separator(context.palette, context.parent);
    }
};

#include "separatorplugin.moc"
