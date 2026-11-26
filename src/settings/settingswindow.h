#pragma once

#include "panel/config.h"

#include <QString>
#include <QWidget>

#include <functional>

class Catalog;
class Panel;
class PaletteEditor;
class QLabel;
class QPushButton;
class QStackedWidget;
class QTreeWidget;
class QTreeWidgetItem;
class Services;

// The settings window: the tree of shelves and palette beside the selected node's page, with
// Cancel, Apply and Done in a well below. The pages edit what the panel draws from; the tree edits
// the shelf's order, and Add puts a New Item that a click on a type turns into an item.
class SettingsWindow : public QWidget {
    Q_OBJECT

public:
    // `catalog` is the panel's, which Browse… adds types to; `services` decides which can run.
    SettingsWindow(Panel& panel, Config& config, PaletteEditor& palette, Catalog& catalog,
        const Services& services);

    // Shows the page of the item `key`, if it has one.
    void select(const QString& key);
    // Calls `then` once nothing is unsettled: at once where the window is closed or has no
    // changes, else after asking whether to keep them.
    void leave(std::function<void()> then);

signals:
    // Cancel put the config back as it was when the window opened, for the panel to take again.
    void configRestored();

protected:
    void showEvent(QShowEvent* event) override;
    void paintEvent(QPaintEvent* event) override;
    void closeEvent(QCloseEvent* event) override;

private:
    void makeTree();
    // The two panes and the well, with the tree's box and the buttons in them.
    void makeFrame();
    // A node under `parent`, or at the top, showing `page`, with the icon at the resource `icon`
    // if there is one.
    QTreeWidgetItem* addNode(
        QTreeWidgetItem* parent, const QString& name, QWidget* page, const QString& icon = { });
    // One node under the shelf for each placed item, with its page.
    void makeWidgetPages();
    QTreeWidgetItem* nodeOf(const QString& key) const;
    // The key of the first item after `node` under the shelf, empty if there is none.
    QString keyAfter(QTreeWidgetItem* node) const;
    void showName(const QString& key);
    // Each item shows its type's icon, or a warning where the shelf cuts it off.
    void showCutOff();
    void showPage();
    void refreshState();
    // The config differs from the copy taken when the window opened, or the palette is unsaved.
    bool changed() const;
    // Apply's and Done's work: saves the palette and takes the config as the new copy.
    bool keepChanges();
    // Cancel's work: the config and the palette as they were when the window opened.
    void undoChanges();
    // Puts a New Item before or after the selected node, or at the shelf's start or end.
    void addBeside(bool after);
    // Takes the New Item away once another node is selected.
    void dropNewItem();
    // The New Item becomes an item of `type`.
    void place(const QString& type);
    // The New Item becomes an item of the type the plug-in `file` offers, which is added to the
    // catalog and kept for the next start.
    void browse(const QString& file);
    // The node `node` has been dropped on the shelf.
    void moved(QTreeWidgetItem* node);

    Panel& m_panel;
    Config& m_config;
    // The config as it was when the window opened.
    Config m_opened;
    QString m_configPath;
    PaletteEditor& m_palette;
    Catalog& m_catalog;
    const Services& m_services;
    QWidget* m_left;
    QWidget* m_right;
    QWidget* m_well;
    QTreeWidget* m_tree;
    QStackedWidget* m_stack;
    QTreeWidgetItem* m_shelf = nullptr;
    QTreeWidgetItem* m_newItem = nullptr;
    QPushButton* m_before;
    QPushButton* m_after;
    QLabel* m_state;
    QPushButton* m_cancel;
    QPushButton* m_apply;
    QPushButton* m_done;
};
