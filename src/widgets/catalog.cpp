#include "widgets/catalog.h"
#include "sdk/itemplugin.h"

#include <QJsonObject>
#include <QPluginLoader>

#include <algorithm>
#include <array>
#include <utility>
#include <vector>

using namespace Qt::StringLiterals;

namespace {

// The built-ins' order; the static plug-ins come in no order of their own.
constexpr std::array<QStringView, 7> order { u"clock", u"worldview", u"tasks", u"separator",
    u"media", u"sound", u"tray" };

struct Type {
    QString id;
    QString name;
    QStaticPlugin plugin;
};

// The item types linked in, from their metadata.
std::vector<Type> itemTypes()
{
    const QLatin1StringView iid(qobject_interface_iid<ItemPlugin*>());
    std::vector<Type> types;
    for (const QStaticPlugin& plugin : QPluginLoader::staticPlugins()) {
        const QJsonObject metaData = plugin.metaData();
        if (metaData.value("IID"_L1).toString() != iid)
            continue;
        const QJsonObject item = metaData.value("MetaData"_L1).toObject();
        types.push_back(
            { item.value("id"_L1).toString(), item.value("name"_L1).toString(), plugin });
    }
    return types;
}

const ItemPlugin* pluginOf(const Type& type)
{
    return qobject_cast<ItemPlugin*>(type.plugin.instance());
}

} // namespace

QStringList offeredWidgets(const Services& services)
{
    std::vector<Type> types = itemTypes();
    const auto rank = [](const Type& type) {
        return std::pair(std::ranges::find(order, type.id) - order.begin(), type.id);
    };
    std::ranges::sort(types, { }, rank);
    QStringList offered;
    for (const Type& type : types)
        if (pluginOf(type)->unavailable(services).isEmpty())
            offered.append(type.id);
    return offered;
}

QString widgetName(QStringView id)
{
    const std::vector<Type> types = itemTypes();
    const auto type = std::ranges::find(types, id, &Type::id);
    return type == types.end() ? id.toString() : type->name;
}

ShelfWidget* createWidget(QStringView id, const ItemContext& context)
{
    const std::vector<Type> types = itemTypes();
    const auto type = std::ranges::find(types, id, &Type::id);
    if (type == types.end()) {
        qWarning("no widget called %s", qUtf8Printable(id.toString()));
        return nullptr;
    }
    const ItemPlugin* plugin = pluginOf(*type);
    if (const QString why = plugin->unavailable(context.services); !why.isEmpty()) {
        qWarning("%s: %s", qUtf8Printable(id.toString()), qUtf8Printable(why));
        return nullptr;
    }
    return plugin->create(context);
}
