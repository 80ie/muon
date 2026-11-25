#pragma once

#include <QObject>
#include <QString>

class ItemStore;
class QWidget;
class Services;
class ShelfWidget;
struct Palette;

// What a new item is made from.
struct ItemContext {
    const Palette& palette;
    // The item reads its settings from it and writes them back.
    ItemStore* store;
    Services& services;
    QWidget* parent;
};

// A type of item. Its metadata, id, name, description, which shelves it fits and whether there can
// be only one, comes in the plug-in's JSON, which the program reads without loading the plug-in.
class ItemPlugin {
public:
    virtual ~ItemPlugin() = default;

    // Why the type cannot run with `services`, or empty if it can.
    virtual QString unavailable(const Services& services) const = 0;
    virtual ShelfWidget* create(const ItemContext& context) const = 0;
};

Q_DECLARE_INTERFACE(ItemPlugin, "jian.Item/2")
