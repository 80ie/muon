#include "sdk/itemplugin.h"
#include "widgets/clock.h"

#include <QObject>

class ClockPlugin : public QObject, public ItemPlugin {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID "jian.Item/2" FILE "clock.json")
    Q_INTERFACES(ItemPlugin)

public:
    QString unavailable(const Services&) const override { return { }; }

    ShelfWidget* create(const ItemContext& context) const override
    {
        return new Clock(context.palette, context.store, context.parent);
    }
};

#include "clockplugin.moc"
