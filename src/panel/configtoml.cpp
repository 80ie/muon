#include "panel/configtoml.h"
#include "sdk/fontgroup.h"
#include "widgets/itemstore.h"

#include <QFile>

#include <toml++/toml.hpp>

#include <algorithm>
#include <iterator>
#include <limits>
#include <map>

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

// The dotted name of the table of the shelf on `edge`.
QString shelfName(Qt::Edge edge) { return u"shelf."_s + qstring(edgeName(edge)); }

// The keys of one shelf's table, named `name`; `items` are left as they are where it has none.
void readShelf(
    const Reader& read, const toml::table& table, const QString& name, ShelfConfig& shelf)
{
    shelf.width = read.integer(table, "width", name + u".width"_s).value_or(shelf.width);
    shelf.height = read.integer(table, "height", name + u".height"_s).value_or(shelf.height);
    shelf.spacing = read.integer(table, "spacing", name + u".spacing"_s, 0, tallestSpacing)
                        .value_or(shelf.spacing);
    shelf.standardIncrements
        = read.flag(table, "standardincrements", name + u".standardincrements"_s)
              .value_or(shelf.standardIncrements);
    shelf.open = read.flag(table, "open", name + u".open"_s).value_or(shelf.open);
    shelf.autoShow = read.flag(table, "autoshow", name + u".autoshow"_s).value_or(shelf.autoShow);
    shelf.items = read.keys(table, "items", name + u".items"_s).value_or(shelf.items);
    shelf.name = read.text(table, "name", name + u".name"_s).value_or(shelf.name);
}

// The one shelf that `[shelf]` itself holds in the older form of the file, and its scale.
void readSoleShelf(const Reader& read, const toml::table& table, Config& config)
{
    Qt::Edge edge = Qt::RightEdge;
    if (const std::optional<QString> named = read.text(table, "edge", u"shelf.edge"_s)) {
        if (*named == "left"_L1)
            edge = Qt::LeftEdge;
        else if (*named != "right"_L1)
            read.bad(u"shelf.edge"_s);
    }
    ShelfConfig shelf = Config().shelves.at(Qt::RightEdge);
    readShelf(read, table, u"shelf"_s, shelf);
    config.shelves = { { edge, shelf } };
    config.scale
        = read.integer(table, "scale", u"shelf.scale"_s, 1, largestScale).value_or(config.scale);
}

// A shelf for each edge table under `[shelf]`, or `[shelf]` itself in the older form of the file.
void readShelves(const Reader& read, const toml::table& table, Config& config)
{
    std::map<Qt::Edge, ShelfConfig> shelves;
    for (const auto& [key, value] : table) {
        const std::optional<Qt::Edge> edge = edgeNamed(key.str());
        const QString name = u"shelf."_s + qstring(key.str());
        if (edge && value.is_table())
            readShelf(read, *value.as_table(), name, shelves[*edge]);
        else if (edge || value.is_table())
            read.bad(name);
    }
    if (shelves.empty())
        readSoleShelf(read, table, config);
    else
        config.shelves = std::move(shelves);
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
    const bool group = (item.type.isEmpty() ? key : item.type) == groupType;
    item.titlebar = read.flag(table, "titlebar", name + u".titlebar"_s);
    if (item.titlebar == group)
        item.titlebar.reset();
    item.collapsed = read.flag(table, "collapsed", name + u".collapsed"_s).value_or(false);
    if (const std::optional<QPoint> at = read.point(table, "position", name + u".position"_s))
        config.windowPositions[key] = *at;
    if (const toml::table* settings = read.table(table, "settings", name + u".settings"_s))
        item.settings = read.settings(*settings, name + u".settings"_s);
    if (group)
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

// Leaves each key its first place over all shelves, and gives the keys placed, in order.
QStringList placeShelves(const Reader& read, Config& config)
{
    QStringList placed;
    for (auto& [edge, shelf] : config.shelves)
        shelf.items = placeOnce(read, shelf.items, shelfName(edge) + u".items"_s, config, placed);
    return placed;
}

// The scale, the corners, and the font in the keys an item's font is kept in, a missing part the
// default's.
void readWorkspace(const Reader& read, const toml::table& workspace, Config& config)
{
    const paint::FontParts font
        = readFont(ItemStore(u"workspace"_s, read.settings(workspace, u"workspace"_s)), QString());
    const paint::FontChoice& base = config.font;
    config.scale = read.integer(workspace, "scale", u"workspace.scale"_s, 1, largestScale)
                       .value_or(config.scale);
    if (const std::optional<QString> corners
        = read.text(workspace, "corners", u"workspace.corners"_s)) {
        if (*corners == "vertical"_L1)
            config.corners = Qt::Vertical;
        else if (*corners != "horizontal"_L1)
            read.bad(u"workspace.corners"_s);
    }
    config.font = { font.family.value_or(base.family), font.style.value_or(base.style),
        font.quality.value_or(base.quality), font.points.value_or(base.points) };
}

} // namespace

std::string_view edgeName(Qt::Edge edge)
{
    switch (edge) {
    case Qt::LeftEdge:
        return "left";
    case Qt::RightEdge:
        return "right";
    case Qt::TopEdge:
        return "top";
    case Qt::BottomEdge:
        return "bottom";
    }
    Q_UNREACHABLE_RETURN({ });
}

std::optional<Qt::Edge> edgeNamed(std::string_view name)
{
    for (const Qt::Edge edge : { Qt::LeftEdge, Qt::RightEdge, Qt::TopEdge, Qt::BottomEdge })
        if (edgeName(edge) == name)
            return edge;
    return std::nullopt;
}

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
        readShelves(read, *shelf, config);
    QStringList windowed;
    if (const toml::table* items = read.table(parsed.table(), "items", u"items"_s))
        for (const auto& [key, item] : *items) {
            if (const toml::table* table = item.as_table())
                readItem(read, qstring(key.str()), *table, config, windowed);
            else
                read.bad(u"items."_s + qstring(key.str()));
        }
    const QStringList placed = placeShelves(read, config);
    // A group off every shelf holds nothing, as after it is removed.
    std::map<QString, QStringList> groups;
    for (const QString& key : placed)
        if (const QStringList keys = config.groupItems(key); !keys.isEmpty())
            groups[key] = keys;
    config.setGroups(groups);
    for (const QString& key : placed)
        if (windowed.contains(key))
            config.poppedOut.append(key);
    if (const toml::table* exports = read.table(parsed.table(), "exports", u"exports"_s))
        config.exportOnSave = read.flag(*exports, "onsave", u"exports.onsave"_s).value_or(false);
    if (const toml::table* workspace = read.table(parsed.table(), "workspace", u"workspace"_s))
        readWorkspace(read, *workspace, config);
    return config;
}
