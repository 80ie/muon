#include "widgets/catalog.h"
#include "panel/config.h"
#include "panel/layout.h"
#include "sdk/itemplugin.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonObject>
#include <QPluginLoader>

#include <algorithm>
#include <array>
#include <memory>
#include <utility>

using namespace Qt::StringLiterals;

namespace {

// The built-ins' order, Group first as in Photon's list; plug-ins come in no order of their own.
constexpr std::array<QStringView, 8> order { groupType, u"clock", u"worldview", u"tasks",
    u"separator", u"media", u"sound", u"tray" };

constexpr QLatin1StringView pluginIcon = ":/icons/settings/big/plugin.png"_L1;
constexpr QLatin1StringView pluginTreeIcon = ":/icons/settings/tree/tree_plugin.png"_L1;

// Why this muon cannot use the plug-in, or empty if it can. One for another Qt keeps its metadata
// and has Qt's reason as its error; a good one has the error a new loader has.
QString refusal(const QPluginLoader& loader)
{
    const QJsonObject metaData = loader.metaData();
    if (metaData.isEmpty() || loader.errorString() != QPluginLoader().errorString())
        return loader.errorString();
    const QLatin1StringView expected(qobject_interface_iid<ItemPlugin*>());
    if (const QString iid = metaData.value("IID"_L1).toString(); iid != expected)
        return u"built for %1, not %2"_s.arg(iid, expected);
    if (metaData.value("MetaData"_L1).toObject().value("id"_L1).toString().isEmpty())
        return u"no id"_s;
    return { };
}

QStringList fitsOf(const QJsonObject& item)
{
    QStringList fits;
    for (const QJsonValue& shelf : item.value("fits"_L1).toArray())
        fits.append(shelf.toString());
    return fits;
}

ItemType typeOf(const QJsonObject& item, std::unique_ptr<QPluginLoader> loader)
{
    return { item.value("id"_L1).toString(), item.value("name"_L1).toString(),
        item.value("description"_L1)
            .toString(u"This item type is a plugin. A shelf plug-in adds functionality to your "
                      "shelf."_s),
        item.value("icon"_L1).toString(pluginIcon),
        item.value("treeIcon"_L1).toString(pluginTreeIcon), fitsOf(item),
        item.value("single"_L1).toBool(), std::move(loader) };
}

const ItemPlugin* pluginOf(const ItemType& type)
{
    QObject* instance = type.loader->instance();
    if (!instance)
        qWarning("%s: %s", qUtf8Printable(type.loader->fileName()),
            qUtf8Printable(type.loader->errorString()));
    return qobject_cast<ItemPlugin*>(instance);
}

} // namespace

QString shelfKind(Qt::Edge side) { return isHorizontal(side) ? u"horizontal"_s : u"side"_s; }

QStringList pluginDirectories()
{
    return { QCoreApplication::applicationDirPath() + u"/../lib/muon/plugins"_s,
        QDir::homePath() + u"/.local/lib/muon/plugins"_s };
}

bool linkPlugin(const QString& file, const QString& directory)
{
    const QFileInfo target(file);
    const QString link = QDir(directory).filePath(target.fileName());
    const QFileInfo there(link);
    if (there.canonicalFilePath() == target.canonicalFilePath())
        return true;
    if (there.exists() || there.isSymLink()) {
        qWarning("%s: not replaced by a link to %s", qUtf8Printable(link), qUtf8Printable(file));
        return false;
    }
    if (!QDir().mkpath(directory) || !QFile::link(target.absoluteFilePath(), link)) {
        qWarning("%s: cannot be linked to %s", qUtf8Printable(link), qUtf8Printable(file));
        return false;
    }
    return true;
}

Catalog::Catalog(const QStringList& directories)
{
    m_types.push_back({ groupType.toString(), u"Group"_s,
        u"A group holds items in a column or a row."_s, u":/icons/settings/big/group.png"_s,
        u":/icons/settings/tree/group.png"_s, { u"side"_s, u"horizontal"_s }, false, nullptr });
    QStringList seen;
    for (const QString& directory : directories) {
        const QDir dir(directory);
        // The same directory twice, as with a program installed under ~/.local.
        if (dir.canonicalPath().isEmpty() || seen.contains(dir.canonicalPath()))
            continue;
        seen.append(dir.canonicalPath());
        for (const QString& file : dir.entryList({ u"*.so"_s }, QDir::Files, QDir::Name))
            add(dir.filePath(file));
    }
}

QString Catalog::add(const QString& file, const QString& linkDirectory)
{
    auto loader = std::make_unique<QPluginLoader>(file);
    if (const QString why = refusal(*loader); !why.isEmpty()) {
        qWarning("%s: refused: %s", qUtf8Printable(loader->fileName()), qUtf8Printable(why));
        return { };
    }
    const QJsonObject item = loader->metaData().value("MetaData"_L1).toObject();
    const QString id = item.value("id"_L1).toString();
    if (std::ranges::find(m_types, id, &ItemType::id) != m_types.end())
        return id;
    if (!linkDirectory.isEmpty() && !linkPlugin(file, linkDirectory))
        return { };
    m_types.push_back(typeOf(item, std::move(loader)));
    const auto rank = [](const ItemType& type) {
        return std::pair(std::ranges::find(order, type.id) - order.begin(), type.id);
    };
    std::ranges::sort(m_types, { }, rank);
    return id;
}

QStringList Catalog::offered(const Services& services) const
{
    QStringList offered;
    for (const ItemType& type : m_types) {
        const ItemPlugin* plugin = type.loader ? pluginOf(type) : nullptr;
        if (!type.loader || (plugin && plugin->unavailable(services).isEmpty()))
            offered.append(type.id);
    }
    return offered;
}

bool Catalog::fits(QStringView id, QStringView shelf) const
{
    const auto type = std::ranges::find(m_types, id, &ItemType::id);
    return type == m_types.end() || type->fits.contains(shelf);
}

QStringList Catalog::fitting(
    QStringView shelf, const QStringList& offered, const QStringList& placed) const
{
    QStringList ids;
    for (const ItemType& type : m_types)
        if (type.fits.contains(shelf) && offered.contains(type.id)
            && !(type.single && placed.contains(type.id)))
            ids.append(type.id);
    return ids;
}

QString Catalog::name(QStringView id) const
{
    const auto type = std::ranges::find(m_types, id, &ItemType::id);
    return type == m_types.end() ? id.toString() : type->name;
}

QString Catalog::description(QStringView id) const
{
    const auto type = std::ranges::find(m_types, id, &ItemType::id);
    return type == m_types.end() ? QString() : type->description;
}

QPixmap Catalog::icon(QStringView id) const
{
    const auto type = std::ranges::find(m_types, id, &ItemType::id);
    return QPixmap(type == m_types.end() ? QString(pluginIcon) : type->icon);
}

QPixmap Catalog::treeIcon(QStringView id) const
{
    const auto type = std::ranges::find(m_types, id, &ItemType::id);
    return QPixmap(type == m_types.end() ? QString(pluginTreeIcon) : type->treeIcon);
}

ShelfWidget* Catalog::create(QStringView type, const ItemContext& context) const
{
    const auto found = std::ranges::find(m_types, type, &ItemType::id);
    if (found == m_types.end()) {
        qWarning("no widget called %s", qUtf8Printable(type.toString()));
        return nullptr;
    }
    if (!found->loader) {
        qWarning("%s: made by the shelf, not a plug-in", qUtf8Printable(type.toString()));
        return nullptr;
    }
    const ItemPlugin* plugin = pluginOf(*found);
    if (!plugin)
        return nullptr;
    if (const QString why = plugin->unavailable(context.services); !why.isEmpty()) {
        qWarning("%s: %s", qUtf8Printable(type.toString()), qUtf8Printable(why));
        return nullptr;
    }
    return plugin->create(context);
}
