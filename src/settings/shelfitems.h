#pragma once

#include <QObject>
#include <QString>

class Catalog;
class Panel;
class QStackedWidget;
class QTreeWidget;
class QTreeWidgetItem;
class Services;
struct Config;
struct Palette;

// The nodes under the Shelf, each with its page: one for every placed item, which follow the panel,
// and the New Item that Add puts among them, which a click on a type turns into an item. A drop on
// the tree moves an item on the panel.
class ShelfItems : public QObject {
    Q_OBJECT

public:
    // The nodes go under `shelf`, a node of a tree, and their pages into `stack`. `catalog` is the
    // panel's, which Browse… adds types to; `services` decides which can run.
    ShelfItems(Panel& panel, Config& config, const QString& configPath, const Palette& palette,
        Catalog& catalog, const Services& services, QTreeWidgetItem& shelf, QStackedWidget& stack,
        QObject* parent);

    // One node for each placed item, in the panel's order, with the selection kept where it can be.
    void rebuild();
    QTreeWidgetItem* nodeOf(const QString& key) const;
    // Whether Add can put a New Item beside `node`: the Shelf or one of its items.
    bool canAddBeside(const QTreeWidgetItem* node) const;
    // Puts a New Item before or after the selected node, or at the shelf's start or end.
    void addBeside(bool after);

signals:
    // The nodes are made again and a node is selected, whose page is to show.
    void rebuilt();

private:
    // The key of the first item after `node` under the shelf, empty if there is none.
    QString keyAfter(QTreeWidgetItem* node) const;
    void showName(const QString& key);
    // Each item shows its type's icon, or a warning where the shelf cuts it off.
    void showCutOff();
    // Takes the New Item away once another node is selected.
    void dropNewItem();
    // The New Item becomes an item of `type`, put in front of `before`.
    void place(const QString& type, const QString& before);
    // The New Item becomes an item of the type the plug-in `file` offers, which is added to the
    // catalog and kept for the next start.
    void browse(const QString& file);
    // The node `node` has been dropped on the shelf.
    void moved(QTreeWidgetItem* node);

    Panel& m_panel;
    Config& m_config;
    QString m_configPath;
    const Palette& m_palette;
    Catalog& m_catalog;
    const Services& m_services;
    QTreeWidgetItem& m_shelf;
    QTreeWidget* m_tree;
    QStackedWidget& m_stack;
    QTreeWidgetItem* m_newItem = nullptr;
};
