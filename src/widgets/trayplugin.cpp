#include "sdk/itemplugin.h"
#include "sdk/services.h"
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
        if (services.live() && !services.xWindows())
            return u"no X to embed stalonetray through"_s;
        if (services.live() && QStandardPaths::findExecutable(u"stalonetray"_s).isEmpty())
            return u"stalonetray is not installed"_s;
        return { };
    }

    ShelfWidget* create(const ItemContext& context) const override
    {
        return new Tray(context.palette, context.services.xWindows(), context.parent);
    }
};

#include "trayplugin.moc"
