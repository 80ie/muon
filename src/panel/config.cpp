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
    return found != items.end() && found->second.titlebar.value_or(false);
}

void Config::setTitlebar(const QString& key, bool on)
{
    ItemConfig& item = items[key];
    item.titlebar = on ? std::optional(true) : std::nullopt;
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
