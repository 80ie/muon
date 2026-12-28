#include "sdk/itemplugin.h"
#include "sdk/services.h"
#include "widgets/tasks.h"

#include <QObject>

using namespace Qt::StringLiterals;

class TasksPlugin : public QObject, public ItemPlugin {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID "muon.Item/6" FILE "tasks.json")
    Q_INTERFACES(ItemPlugin)

public:
    QString unavailable(const Services& services) const override
    {
        if (services.live() && !services.windows())
            return u"the desktop lists no windows"_s;
        return { };
    }

    ShelfWidget* create(const ItemContext& context) const override
    {
        return new Tasks(
            context.palette, context.store, context.services.windows(), context.parent);
    }
};

#include "tasksplugin.moc"
