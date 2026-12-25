#pragma once

#include <QPixmap>
#include <QPluginLoader>
#include <QStringList>

#include <memory>
#include <vector>

class Services;
class ShelfWidget;
struct ItemContext;

// A type of item some plug-in offers, from the plug-in's metadata, or the program's own Group.
struct ItemType {
    QString id;
    QString name;
    QString description;
    // Resource paths of the icon the item page shows large and of the tree's. A path into the
    // plug-in's own resources does not resolve before it is loaded.
    QString icon;
    QString treeIcon;
    // The shelves it fits: "side", "horizontal".
    QStringList fits;
    // At most one on a shelf.
    bool single = false;
    // Loads the plug-in when asked for its instance. None for Group, which the shelf makes.
    std::unique_ptr<QPluginLoader> loader;
};

// The kind of the shelf at `side`, as a type's `fits` names it.
QString shelfKind(Qt::Edge side);

// Where plug-ins are looked for: beside the program's `lib`, then the user's.
QStringList pluginDirectories();

// A symbolic link to `file` in `directory`, which is made if need be, so that the next start finds
// the plug-in there. True if one is there afterwards, made now or before, or if `file` is itself
// there. False after a warning if a different file of that name is there, or none can be made.
bool linkPlugin(const QString& file, const QString& directory);

// Group, then the item types the plug-ins in some directories offer, in the panel's default order.
// Each plug-in's metadata is read without loading it, and the first of an id wins. A plug-in built
// for another muon or Qt is refused with a warning.
class Catalog {
public:
    explicit Catalog(const QStringList& directories);

    // Adds the type the plug-in `file` offers and gives its id, the same as an id already there, or
    // none after a warning if it is refused. A new type is first linked in `linkDirectory`, if
    // given, and not added if that fails.
    QString add(const QString& file, const QString& linkDirectory = { });

    const std::vector<ItemType>& types() const { return m_types; }
    // The types that can run here: Group always. World View needs fvwm and the tray stalonetray,
    // when there is X to run them on.
    QStringList offered(const Services& services) const;
    // Whether an item of the type `id` can be on a shelf of the kind `shelf`. True where there is
    // no such type, which nothing makes anyway.
    bool fits(QStringView id, QStringView shelf) const;
    // The ids of the types that fit `shelf` and are in `offered`, in the catalog's order, leaving
    // out single ones whose id is in `placed`.
    QStringList fitting(
        QStringView shelf, const QStringList& offered, const QStringList& placed) const;
    // The name of the type `id`.
    QString name(QStringView id) const;
    // The one sentence on what the type `id` does, empty where there is no such type.
    QString description(QStringView id) const;
    // The large icon and the tree's of the type `id`; the generic plug-in's where there is no
    // such type, or where it names none.
    QPixmap icon(QStringView id) const;
    QPixmap treeIcon(QStringView id) const;
    // A new item of the type `type`, or nullptr if there is none, it cannot run here or no plug-in
    // makes it (Group).
    ShelfWidget* create(QStringView type, const ItemContext& context) const;

private:
    std::vector<ItemType> m_types;
};
