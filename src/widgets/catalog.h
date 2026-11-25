#pragma once

#include <QPluginLoader>
#include <QStringList>

#include <memory>
#include <vector>

class Services;
class ShelfWidget;
struct ItemContext;

// A type of item some plug-in offers, from the plug-in's metadata.
struct ItemType {
    QString id;
    QString name;
    QString description;
    // The shelves it fits: "side".
    QStringList fits;
    // At most one on a shelf.
    bool single = false;
    // Loads the plug-in when asked for its instance.
    std::unique_ptr<QPluginLoader> loader;
};

// Where plug-ins are looked for: beside the program's `lib`, then the user's.
QStringList pluginDirectories();

// The item types the plug-ins in some directories offer, in the panel's default order. Each
// plug-in's metadata is read without loading it, and the first of an id wins. A plug-in built for
// another jian or Qt is refused with a warning.
class Catalog {
public:
    explicit Catalog(const QStringList& directories);

    const std::vector<ItemType>& types() const { return m_types; }
    // The types that can run here. World View needs fvwm and the tray stalonetray, when there is
    // X to run them on.
    QStringList offered(const Services& services) const;
    // The ids of the types that fit `shelf` and are in `offered`, in the catalog's order, leaving
    // out single ones whose id is in `placed`.
    QStringList fitting(
        QStringView shelf, const QStringList& offered, const QStringList& placed) const;
    // What edit mode calls the type `id`.
    QString name(QStringView id) const;
    // The one sentence on what the type `id` does, empty where there is no such type.
    QString description(QStringView id) const;
    // A new item of the type `type`, or nullptr if there is none or it cannot run here.
    ShelfWidget* create(QStringView type, const ItemContext& context) const;

private:
    std::vector<ItemType> m_types;
};
