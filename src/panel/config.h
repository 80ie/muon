#pragma once

#include "paint/font.h"

#include <QPoint>
#include <QString>
#include <QStringList>
#include <QVariantMap>

#include <map>
#include <optional>

constexpr int tallestSpacing = 20;
constexpr int largestScale = 4;
// The type of an item that holds items, which the program makes and no plug-in brings.
constexpr QStringView groupType = u"group";

// What the config keeps of one item, besides where its window was.
struct ItemConfig {
    // The item's type, empty where it is the item's key.
    QString type;
    // What the user calls the item, empty where it is its type's name.
    QString name;
    // The plug-in's settings, kept for it to read and write.
    QVariantMap settings;
    // Face above and below the docked widget.
    int padding = 0;
    // Unset where the item's type decides.
    std::optional<bool> titlebar = std::nullopt;
    // Shows the titlebar alone. Only an item with a titlebar can be.
    bool collapsed = false;
    // A group's items, in order.
    QStringList items = { };

    bool empty() const
    {
        return type.isEmpty() && name.isEmpty() && settings.isEmpty() && padding == 0 && !titlebar
            && !collapsed && items.isEmpty();
    }
    bool operator==(const ItemConfig&) const = default;
};

struct Config {
    Qt::Edge side = Qt::RightEdge;
    int width = 160;
    int spacing = 0;
    // Screen pixels to each of the shelf's, as Qt's scale factor. Read at start.
    int scale = 1;
    // The shelf's items, in order. A group's are in its `ItemConfig::items`.
    QStringList widgets { QStringLiteral("clock"), QStringLiteral("worldview"),
        QStringLiteral("tasks"), QStringLiteral("separator"), QStringLiteral("media"),
        QStringLiteral("sound"), QStringLiteral("tray") };
    // Items out of the panel in windows of their own, in the shelf's order, each group's items
    // after it. Each keeps its place on the shelf, where it docks again.
    QStringList poppedOut;
    // Where each widget's window was last, kept once it docks for the next time it pops out.
    std::map<QString, QPoint> windowPositions;
    // Each item by its key, shelf or not. An item whose type is missing or cannot run stays as it
    // was.
    std::map<QString, ItemConfig> items;
    bool exportOnSave = false;
    // The workspace's: an item's font takes from it each part it leaves unset.
    paint::FontChoice font = paint::textChoice();

    // The type of the item `key`, which is the key where the config says nothing else.
    QString typeOf(const QString& key) const;
    // Makes the item `key` one of `type`; its own key is the type's where they are the same.
    void setType(const QString& key, const QString& type);
    // The key for a new item of `type`: the type's own, else the type with 2, 3, ... after it, the
    // first that is not in `order` and does not belong to another type in the config. An item
    // taken off the shelf has its key back, and its settings.
    QString newKey(const QString& type, const QStringList& order) const;
    // The settings of the item `key`, empty where the config has none.
    QVariantMap settings(const QString& key) const;
    void setSettings(const QString& key, const QVariantMap& values);
    // The name the config gives the item `key`, empty where it gives none.
    QString name(const QString& key) const;
    void setName(const QString& key, const QString& name);
    int padding(const QString& key) const;
    void setPadding(const QString& key, int padding);
    // On for a group and off for every other type, unless the config says otherwise.
    bool titlebar(const QString& key) const;
    void setTitlebar(const QString& key, bool on);
    bool collapsed(const QString& key) const;
    void setCollapsed(const QString& key, bool collapsed);
    // The items of the group `key`, in order.
    QStringList groupItems(const QString& key) const;
    void setGroupItems(const QString& key, const QStringList& keys);
    // Gives each group in `groups` its items, and every other group none.
    void setGroups(const std::map<QString, QStringList>& groups);

    bool operator==(const Config&) const = default;
};
