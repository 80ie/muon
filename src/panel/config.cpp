#include "panel/config.h"

QString Config::typeOf(const QString& key) const
{
    const auto found = items.find(key);
    return found == items.end() || found->second.type.isEmpty() ? key : found->second.type;
}

void Config::setType(const QString& key, const QString& type)
{
    ItemConfig& item = items[key];
    item.type = type == key ? QString() : type;
    if (item.empty())
        items.erase(key);
}

QString Config::newKey(const QString& type, const QStringList& order) const
{
    for (int n = 1;; ++n) {
        const QString key = n == 1 ? type : type + QString::number(n);
        if (!order.contains(key) && (!items.contains(key) || typeOf(key) == type))
            return key;
    }
}

QVariantMap Config::settings(const QString& key) const
{
    const auto found = items.find(key);
    return found == items.end() ? QVariantMap() : found->second.settings;
}

void Config::setSettings(const QString& key, const QVariantMap& values)
{
    ItemConfig& item = items[key];
    item.settings = values;
    if (item.empty())
        items.erase(key);
}

QString Config::name(const QString& key) const
{
    const auto found = items.find(key);
    return found == items.end() ? QString() : found->second.name;
}

void Config::setName(const QString& key, const QString& name)
{
    ItemConfig& item = items[key];
    item.name = name;
    if (item.empty())
        items.erase(key);
}

int Config::padding(const QString& key) const
{
    const auto found = items.find(key);
    return found == items.end() ? 0 : found->second.padding;
}

void Config::setPadding(const QString& key, int padding)
{
    ItemConfig& item = items[key];
    item.padding = padding;
    if (item.empty())
        items.erase(key);
}

bool Config::titlebar(const QString& key) const
{
    const auto found = items.find(key);
    const std::optional<bool> on = found == items.end() ? std::nullopt : found->second.titlebar;
    return on.value_or(typeOf(key) == groupType);
}

void Config::setTitlebar(const QString& key, bool on)
{
    const bool byType = typeOf(key) == groupType;
    ItemConfig& item = items[key];
    item.titlebar = on == byType ? std::nullopt : std::optional(on);
    if (item.empty())
        items.erase(key);
}

bool Config::collapsed(const QString& key) const
{
    const auto found = items.find(key);
    return found != items.end() && found->second.collapsed;
}

void Config::setCollapsed(const QString& key, bool collapsed)
{
    ItemConfig& item = items[key];
    item.collapsed = collapsed;
    if (item.empty())
        items.erase(key);
}

QStringList Config::groupItems(const QString& key) const
{
    const auto found = items.find(key);
    return found == items.end() ? QStringList() : found->second.items;
}

void Config::setGroupItems(const QString& key, const QStringList& keys)
{
    ItemConfig& item = items[key];
    item.items = keys;
    if (item.empty())
        items.erase(key);
}

void Config::setGroups(const std::map<QString, QStringList>& groups)
{
    for (auto& [key, item] : items)
        if (!groups.contains(key))
            item.items.clear();
    std::erase_if(items, [](const auto& entry) { return entry.second.empty(); });
    for (const auto& [key, keys] : groups)
        setGroupItems(key, keys);
}

QStringList Config::withGroupItems(const QStringList& keys) const
{
    QStringList all;
    for (const QString& key : keys) {
        all.append(key);
        all.append(withGroupItems(groupItems(key)));
    }
    return all;
}

QStringList Config::placed() const
{
    QStringList all;
    for (const auto& [edge, shelf] : shelves)
        all.append(withGroupItems(shelf.items));
    return all;
}
