#pragma once

#include <QObject>
#include <QString>

#include <vector>

class Catalog;
class Panel;
class PaletteEditor;
class QStackedWidget;
class QTreeWidget;
class QTreeWidgetItem;
class Services;
class Shelves;

// The Shelf nodes under the Workspace, one for each panel with its page. Under each, a node with
// its page for every item on the shelf, and the New Item that Add puts among them, which a click
// on a type turns into an item. A drop on the tree moves an item, to another shelf too.
class ShelfNodes : public QObject {
    Q_OBJECT

public:
    // The nodes go last under `workspace`, a node of a tree, and their pages into `stack`.
    // `catalog` is the panels', which Browse… adds types to; `services` decides which can run.
    ShelfNodes(Shelves& shelves, PaletteEditor& palette, Catalog& catalog, const Services& services,
        QTreeWidgetItem& workspace, QStackedWidget& stack, QObject* parent);

    // The item nodes again, in the panels' order, with the selection kept where it can be.
    void rebuild();
    // The node of the shelf at `edge`, or of its item `key`.
    QTreeWidgetItem* nodeOf(Qt::Edge edge, const QString& key = { }) const;
    // Whether Add has something to add at `node`: an empty shelf at the Workspace while an edge
    // is free, or a New Item beside a Shelf or one of its items.
    bool canAdd(const QTreeWidgetItem* node) const;
    // At the Workspace, a shelf on the first free edge, or `after` on the last. Else a New Item
    // before or after the selected node, or at its shelf's start or end.
    void add(bool after);

signals:
    // The nodes are made again and a node is selected, whose page is to show.
    void rebuilt();

private:
    struct Shelf {
        Panel* panel;
        QTreeWidgetItem* node;
    };
    // What is selected: a shelf's node or one of its items', or any other node.
    struct Selection {
        const Panel* panel = nullptr;
        QString key;
        QTreeWidgetItem* other = nullptr;
    };

    // The shelf whose node is `node` or holds it, or null.
    const Shelf* shelfOf(const QTreeWidgetItem* node) const;
    Selection selection() const;
    void select(const Selection& selected);
    // The shelf nodes again, one for each panel.
    void remake();
    void addShelf(Panel& panel);
    // An empty shelf on a free edge, the last one or the first, which is then selected.
    void addEmptyShelf(bool last);
    void fill(const Shelf& shelf);
    // The key of the first item after `node` under its shelf, empty if there is none.
    QString keyAfter(QTreeWidgetItem* node) const;
    void showName(const QString& key);
    void showShelfNames();
    // Each item shows its type's icon, or a warning where its shelf cuts it off.
    void showCutOff();
    // Takes the New Item away once another node is selected.
    void dropNewItem();
    // The New Item becomes an item of `type` on `panel`, put in front of `before`.
    void place(Panel& panel, const QString& type, const QString& before);
    // The New Item becomes an item of the type the plug-in `file` offers, which is added to the
    // catalog and kept for the next start.
    void browse(const QString& file);
    // The node `node` has been dropped on a shelf.
    void moved(QTreeWidgetItem* node);
    // Its item goes from another shelf to the one at `to`, or the tree goes back as it was.
    void moveAcross(const QString& key, Qt::Edge to, const QString& before);

    Shelves& m_shelves;
    PaletteEditor& m_palette;
    Catalog& m_catalog;
    const Services& m_services;
    QTreeWidgetItem& m_workspace;
    QTreeWidget* m_tree;
    QStackedWidget& m_stack;
    std::vector<Shelf> m_nodes;
    QTreeWidgetItem* m_newItem = nullptr;
};
