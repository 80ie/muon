#include "sdk/itemplugin.h"
#include "sdk/services.h"
#include "widgets/worldview.h"
#include "x11/fvwm.h"

#include <QObject>

using namespace Qt::StringLiterals;

class WorldViewPlugin : public QObject, public ItemPlugin {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID "muon.Item/6" FILE "worldview.json")
    Q_INTERFACES(ItemPlugin)

public:
    QString unavailable(const Services& services) const override
    {
        if (services.live() && !services.windows())
            return u"the desktop lists no windows"_s;
        if (services.xWindows() && !fvwmReachable())
            return u"no fvwm to reach through FvwmCommand"_s;
        return { };
    }

    ShelfWidget* create(const ItemContext& context) const override
    {
        return new WorldView(
            context.palette, context.store, context.services.windows(), context.parent);
    }
};

#include "worldviewplugin.moc"
