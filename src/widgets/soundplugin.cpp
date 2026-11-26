#include "sdk/itemplugin.h"
#include "sdk/services.h"
#include "widgets/sound.h"

#include <QObject>

class SoundPlugin : public QObject, public ItemPlugin {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID "jian.Item/3" FILE "sound.json")
    Q_INTERFACES(ItemPlugin)

public:
    QString unavailable(const Services&) const override { return { }; }

    ShelfWidget* create(const ItemContext& context) const override
    {
        return new Sound(context.palette, context.store, context.services.pulse(), context.parent);
    }
};

#include "soundplugin.moc"
