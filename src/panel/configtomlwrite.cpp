#include "panel/configtoml.h"
#include "sdk/fontgroup.h"

#include <QSaveFile>

#include <toml++/toml.hpp>

#include <map>
#include <sstream>

namespace {

toml::array stringArray(const QStringList& strings)
{
    toml::array array;
    for (const QString& text : strings)
        array.push_back(text.toStdString());
    return array;
}

void putSetting(toml::table& table, const QString& key, const QVariant& value)
{
    const std::string name = key.toStdString();
    switch (value.metaType().id()) {
    case QMetaType::QStringList:
    case QMetaType::QVariantList:
        table.insert_or_assign(name, stringArray(value.toStringList()));
        break;
    case QMetaType::Bool:
        table.insert_or_assign(name, value.toBool());
        break;
    case QMetaType::Int:
    case QMetaType::UInt:
    case QMetaType::Long:
    case QMetaType::ULong:
    case QMetaType::LongLong:
    case QMetaType::ULongLong:
    case QMetaType::Short:
    case QMetaType::UShort:
    case QMetaType::SChar:
    case QMetaType::UChar:
        table.insert_or_assign(name, static_cast<int64_t>(value.toLongLong()));
        break;
    case QMetaType::Double:
    case QMetaType::Float:
        table.insert_or_assign(name, value.toDouble());
        break;
    default:
        table.insert_or_assign(name, value.toString().toStdString());
    }
}

toml::table workspaceTable(const Config& config)
{
    toml::table table;
    table.insert_or_assign("scale", config.scale);
    table.insert_or_assign("corners", config.corners == Qt::Horizontal ? "horizontal" : "vertical");
    const paint::FontChoice& font = config.font;
    const QVariantMap values
        = fontValues(QString(), { font.family, font.style, font.quality, font.points });
    for (const auto& [key, value] : values.asKeyValueRange())
        putSetting(table, key, value);
    return table;
}

toml::table shelfTables(const Config& config)
{
    toml::table tables;
    for (const auto& [edge, shelf] : config.shelves) {
        toml::table table { { "autoshow", shelf.autoShow }, { "height", shelf.height },
            { "items", stringArray(shelf.items) }, { "open", shelf.open },
            { "spacing", shelf.spacing }, { "standardincrements", shelf.standardIncrements },
            { "width", shelf.width } };
        if (!shelf.name.isEmpty())
            table.insert_or_assign("name", shelf.name.toStdString());
        tables.insert_or_assign(edgeName(edge), std::move(table));
    }
    return tables;
}

// The tables of the items that have anything to say.
toml::table itemTables(const Config& config)
{
    std::map<QString, toml::table> tables;
    for (const QString& key : config.poppedOut)
        tables[key].insert_or_assign("window", true);
    for (const auto& [key, at] : config.windowPositions)
        tables[key].insert_or_assign("position", toml::array { at.x(), at.y() });
    for (const auto& [key, item] : config.items) {
        if (!item.type.isEmpty() && item.type != key)
            tables[key].insert_or_assign("type", item.type.toStdString());
        if (!item.name.isEmpty())
            tables[key].insert_or_assign("name", item.name.toStdString());
        if (item.padding)
            tables[key].insert_or_assign("padding", item.padding);
        if (item.titlebar)
            tables[key].insert_or_assign("titlebar", *item.titlebar);
        if (item.collapsed)
            tables[key].insert_or_assign("collapsed", true);
        if (!item.items.isEmpty())
            tables[key].insert_or_assign("items", stringArray(item.items));
        if (item.settings.isEmpty())
            continue;
        toml::table settings;
        for (const auto& [name, value] : item.settings.asKeyValueRange())
            putSetting(settings, name, value);
        tables[key].insert_or_assign("settings", std::move(settings));
    }
    toml::table items;
    for (auto& [key, table] : tables)
        items.insert_or_assign(key.toStdString(), std::move(table));
    return items;
}

} // namespace

bool saveConfig(const Config& config, const QString& path)
{
    toml::table root;
    root.insert_or_assign("exports", toml::table { { "onsave", config.exportOnSave } });
    if (toml::table items = itemTables(config); !items.empty())
        root.insert_or_assign("items", std::move(items));
    root.insert_or_assign("shelf", shelfTables(config));
    root.insert_or_assign("workspace", workspaceTable(config));

    toml::toml_formatter formatter(root, toml::format_flags::allow_unicode_strings);
    std::ostringstream text;
    text << formatter << '\n';
    const std::string bytes = text.str();
    QSaveFile file(path);
    if (file.open(QIODevice::WriteOnly)
        && file.write(bytes.data(), bytes.size()) == qint64(bytes.size()) && file.commit())
        return true;
    qWarning("%s: cannot write", qUtf8Printable(path));
    return false;
}
