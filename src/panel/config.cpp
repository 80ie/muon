#include "panel/config.h"
#include "sdk/fontgroup.h"
#include "widgets/itemstore.h"

#include <QFile>
#include <QSaveFile>

#include <toml++/toml.hpp>

#include <limits>
#include <map>
#include <sstream>

using namespace Qt::StringLiterals;

namespace {

QString qstring(std::string_view text)
{
    return QString::fromUtf8(text.data(), static_cast<qsizetype>(text.size()));
}

// The file being read, for its warnings. A value that is not there is none; one that is there
// and not what is asked for is none too, with one warning naming it by `name`, its dotted key.
class Reader {
public:
    explicit Reader(QString path)
        : m_path(std::move(path))
    {
    }

    void bad(const QString& name) const
    {
        qWarning("%s: bad %s", qUtf8Printable(m_path), qUtf8Printable(name));
    }

    void placedTwice(const QString& key, const QString& name) const
    {
        qWarning("%s: %s placed twice, dropped from %s", qUtf8Printable(m_path),
            qUtf8Printable(key), qUtf8Printable(name));
    }

    const toml::table* table(
        const toml::table& parent, std::string_view key, const QString& name) const
    {
        const toml::node* found = parent.get(key);
        if (found && !found->is_table())
            bad(name);
        return found ? found->as_table() : nullptr;
    }

    std::optional<int> integer(const toml::table& parent, std::string_view key, const QString& name,
        int least = std::numeric_limits<int>::min(),
        int most = std::numeric_limits<int>::max()) const
    {
        const toml::node* found = parent.get(key);
        if (!found)
            return std::nullopt;
        if (const std::optional<int> number = integerOf(*found, least, most))
            return number;
        bad(name);
        return std::nullopt;
    }

    std::optional<bool> flag(
        const toml::table& parent, std::string_view key, const QString& name) const
    {
        const toml::node* found = parent.get(key);
        if (!found)
            return std::nullopt;
        if (const auto* flag = found->as_boolean())
            return flag->get();
        bad(name);
        return std::nullopt;
    }

    std::optional<QString> text(
        const toml::table& parent, std::string_view key, const QString& name) const
    {
        const toml::node* found = parent.get(key);
        if (!found)
            return std::nullopt;
        if (const auto* text = found->as_string())
            return qstring(text->get());
        bad(name);
        return std::nullopt;
    }

    // Items' keys, the empty ones left out.
    std::optional<QStringList> keys(
        const toml::table& parent, std::string_view key, const QString& name) const
    {
        const toml::node* found = parent.get(key);
        if (!found)
            return std::nullopt;
        if (std::optional<QStringList> strings = stringsOf(*found)) {
            strings->removeAll(QString());
            return strings;
        }
        bad(name);
        return std::nullopt;
    }

    // Two integers, x and y.
    std::optional<QPoint> point(
        const toml::table& parent, std::string_view key, const QString& name) const
    {
        const toml::node* found = parent.get(key);
        if (!found)
            return std::nullopt;
        const toml::array* array = found->as_array();
        if (array && array->size() == 2) {
            const std::optional<int> x = integerOf(*array->get(0));
            const std::optional<int> y = integerOf(*array->get(1));
            if (x && y)
                return QPoint(*x, *y);
        }
        bad(name);
        return std::nullopt;
    }

    // An item's settings. A value of a kind they do not hold is left out.
    QVariantMap settings(const toml::table& table, const QString& name) const
    {
        QVariantMap settings;
        for (const auto& [key, value] : table) {
            const QVariant kept = variantOf(value);
            if (kept.isValid())
                settings.insert(qstring(key.str()), kept);
            else
                bad(name + u'.' + qstring(key.str()));
        }
        return settings;
    }

private:
    static std::optional<int> integerOf(const toml::node& node,
        int least = std::numeric_limits<int>::min(), int most = std::numeric_limits<int>::max())
    {
        const auto* number = node.as_integer();
        if (number && number->get() >= least && number->get() <= most)
            return static_cast<int>(number->get());
        return std::nullopt;
    }

    static std::optional<QStringList> stringsOf(const toml::node& node)
    {
        const toml::array* array = node.as_array();
        if (!array)
            return std::nullopt;
        QStringList strings;
        for (const toml::node& element : *array) {
            const auto* text = element.as_string();
            if (!text)
                return std::nullopt;
            strings.append(qstring(text->get()));
        }
        return strings;
    }

    static QVariant variantOf(const toml::node& node)
    {
        if (const auto* text = node.as_string())
            return qstring(text->get());
        if (const auto* number = node.as_integer())
            return static_cast<qlonglong>(number->get());
        if (const auto* flag = node.as_boolean())
            return flag->get();
        if (const auto* real = node.as_floating_point())
            return real->get();
        if (const std::optional<QStringList> strings = stringsOf(node))
            return *strings;
        return { };
    }

    QString m_path;
};

void readShelf(const Reader& read, const toml::table& shelf, Config& config)
{
    if (const std::optional<QString> edge = read.text(shelf, "edge", u"shelf.edge"_s)) {
        if (*edge == "left"_L1)
            config.side = Qt::LeftEdge;
        else if (*edge == "right"_L1)
            config.side = Qt::RightEdge;
        else
            read.bad(u"shelf.edge"_s);
    }
    config.width = read.integer(shelf, "width", u"shelf.width"_s).value_or(config.width);
    config.spacing = read.integer(shelf, "spacing", u"shelf.spacing"_s, 0, tallestSpacing)
                         .value_or(config.spacing);
    config.scale
        = read.integer(shelf, "scale", u"shelf.scale"_s, 1, largestScale).value_or(config.scale);
    config.widgets = read.keys(shelf, "items", u"shelf.items"_s).value_or(config.widgets);
}

// Reads the item `key` into `config`, and into `windowed` if it has a window of its own.
void readItem(const Reader& read, const QString& key, const toml::table& table, Config& config,
    QStringList& windowed)
{
    const QString name = u"items."_s + key;
    ItemConfig item;
    if (const std::optional<QString> type = read.text(table, "type", name + u".type"_s))
        item.type = *type == key ? QString() : *type;
    if (read.flag(table, "window", name + u".window"_s).value_or(false))
        windowed.append(key);
    if (const std::optional<QString> label = read.text(table, "name", name + u".name"_s))
        item.name = *label;
    item.padding
        = read.integer(table, "padding", name + u".padding"_s, 0, tallestSpacing).value_or(0);
    item.titlebar = read.flag(table, "titlebar", name + u".titlebar"_s);
    item.collapsed = read.flag(table, "collapsed", name + u".collapsed"_s).value_or(false);
    if (const std::optional<QPoint> at = read.point(table, "position", name + u".position"_s))
        config.windowPositions[key] = *at;
    if (const toml::table* settings = read.table(table, "settings", name + u".settings"_s))
        item.settings = read.settings(*settings, name + u".settings"_s);
    if ((item.type.isEmpty() ? key : item.type) == "group"_L1)
        item.items = read.keys(table, "items", name + u".items"_s).value_or(QStringList());
    if (!item.empty())
        config.items[key] = item;
}

// `list`, named `name`, without the keys placed already, each with a warning. Places the rest,
// each group's items right after it, so a key keeps its first place in the shelf's order.
QStringList placeOnce(const Reader& read, const QStringList& list, const QString& name,
    Config& config, QStringList& placed)
{
    QStringList kept;
    for (const QString& key : list) {
        if (placed.contains(key)) {
            read.placedTwice(key, name);
            continue;
        }
        kept.append(key);
        placed.append(key);
        const auto group = config.items.find(key);
        if (group == config.items.end() || group->second.items.isEmpty())
            continue;
        group->second.items
            = placeOnce(read, group->second.items, u"items."_s + key + u".items"_s, config, placed);
        if (group->second.empty())
            config.items.erase(group);
    }
    return kept;
}

// The font in the keys an item's font is kept in, each missing part the default's.
void readWorkspace(const Reader& read, const toml::table& workspace, Config& config)
{
    const paint::FontParts font
        = readFont(ItemStore(u"workspace"_s, read.settings(workspace, u"workspace"_s)), QString());
    const paint::FontChoice& base = config.font;
    config.font = { font.family.value_or(base.family), font.style.value_or(base.style),
        font.quality.value_or(base.quality), font.points.value_or(base.points) };
}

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

toml::table workspaceTable(const paint::FontChoice& font)
{
    toml::table table;
    const QVariantMap values
        = fontValues(QString(), { font.family, font.style, font.quality, font.points });
    for (const auto& [key, value] : values.asKeyValueRange())
        putSetting(table, key, value);
    return table;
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

std::optional<Config> loadConfig(const QString& path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        qWarning("%s: cannot read", qUtf8Printable(path));
        return std::nullopt;
    }
    const QByteArray bytes = file.readAll();
    const toml::parse_result parsed
        = toml::parse(std::string_view(bytes.constData(), bytes.size()));
    if (!parsed) {
        qWarning("%s: %s (line %u)", qUtf8Printable(path),
            qUtf8Printable(qstring(parsed.error().description())),
            parsed.error().source().begin.line);
        return std::nullopt;
    }

    const Reader read(path);
    Config config;
    if (const toml::table* shelf = read.table(parsed.table(), "shelf", u"shelf"_s))
        readShelf(read, *shelf, config);
    QStringList windowed;
    if (const toml::table* items = read.table(parsed.table(), "items", u"items"_s))
        for (const auto& [key, item] : *items) {
            if (const toml::table* table = item.as_table())
                readItem(read, qstring(key.str()), *table, config, windowed);
            else
                read.bad(u"items."_s + qstring(key.str()));
        }
    QStringList placed;
    config.widgets = placeOnce(read, config.widgets, u"shelf.items"_s, config, placed);
    for (const QString& key : placed)
        if (windowed.contains(key))
            config.poppedOut.append(key);
    if (const toml::table* exports = read.table(parsed.table(), "exports", u"exports"_s))
        config.exportOnSave = read.flag(*exports, "onsave", u"exports.onsave"_s).value_or(false);
    if (const toml::table* workspace = read.table(parsed.table(), "workspace", u"workspace"_s))
        readWorkspace(read, *workspace, config);
    return config;
}

bool saveConfig(const Config& config, const QString& path)
{
    toml::table shelf;
    shelf.insert_or_assign("edge", config.side == Qt::LeftEdge ? "left" : "right");
    shelf.insert_or_assign("width", config.width);
    shelf.insert_or_assign("spacing", config.spacing);
    shelf.insert_or_assign("scale", config.scale);
    shelf.insert_or_assign("items", stringArray(config.widgets));
    toml::table root;
    root.insert_or_assign("exports", toml::table { { "onsave", config.exportOnSave } });
    if (toml::table items = itemTables(config); !items.empty())
        root.insert_or_assign("items", std::move(items));
    root.insert_or_assign("shelf", std::move(shelf));
    root.insert_or_assign("workspace", workspaceTable(config.font));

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
