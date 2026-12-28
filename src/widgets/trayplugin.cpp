#include "sdk/itemplugin.h"
#include "sdk/services.h"
#include "wayland/statustray.h"
#include "x11/tray.h"

#include <QObject>
#include <QStandardPaths>

using namespace Qt::StringLiterals;

class TrayPlugin : public QObject, public ItemPlugin {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID "muon.Item/6" FILE "tray.json")
    Q_INTERFACES(ItemPlugin)

public:
    QString unavailable(const Services& services) const override
    {
        if (services.xWindows() && QStandardPaths::findExecutable(u"stalonetray"_s).isEmpty())
            return u"stalonetray is not installed"_s;
        return { };
    }

    ShelfWidget* create(const ItemContext& context) const override
    {
        if (context.services.live() && !context.services.xWindows())
            return new StatusTray(context.palette, context.parent);
        return new Tray(context.palette, context.services.xWindows(), context.parent);
    }
};

#include "trayplugin.moc"
