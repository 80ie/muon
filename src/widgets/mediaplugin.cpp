#include "sdk/itemplugin.h"
#include "sdk/services.h"
#include "widgets/media.h"

#include <QObject>

class MediaPlugin : public QObject, public ItemPlugin {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID "jian.Item/3" FILE "media.json")
    Q_INTERFACES(ItemPlugin)

public:
    QString unavailable(const Services&) const override { return { }; }

    ShelfWidget* create(const ItemContext& context) const override
    {
        return new Media(context.palette, context.store, context.services.mpris(), context.parent);
    }
};

#include "mediaplugin.moc"
