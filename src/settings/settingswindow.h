#pragma once

#include "panel/config.h"

#include <QString>
#include <QWidget>

#include <functional>

class Catalog;
class PaletteEditor;
class QLabel;
class QPushButton;
class QStackedWidget;
class QTreeWidget;
class Services;
class ShelfNodes;
class Shelves;

// The settings window: the tree of shelves and palette beside the selected node's page, with
// Cancel, Apply and Done in a well below. The pages edit what the panels draw from; the tree edits
// each shelf's order, and Add puts a New Item that a click on a type turns into an item.
class SettingsWindow : public QWidget {
    Q_OBJECT

public:
    // `catalog` is the panels', which Browse… adds types to; `services` decides which can run.
    SettingsWindow(
        Shelves& shelves, PaletteEditor& palette, Catalog& catalog, const Services& services);

    // Shows the page of the shelf at `shelf`, or of its item `key` if it has one.
    void select(Qt::Edge shelf, const QString& key = { });
    // Calls `then` once nothing is unsettled: at once where the window is closed or has no
    // changes, else after asking whether to keep them.
    void leave(std::function<void()> then);

protected:
    void showEvent(QShowEvent* event) override;
    void paintEvent(QPaintEvent* event) override;
    void closeEvent(QCloseEvent* event) override;

private:
    // The tree of nodes with their pages; `catalog` and `services` are the constructor's.
    void makeTree(Catalog& catalog, const Services& services);
    // The two panes and the well, with the tree's box and the buttons in them.
    void makeFrame();
    void showPage();
    void refreshState();
    // The config differs from the copy taken when the window opened, or the palette is unsaved.
    bool changed() const;
    // Apply's and Done's work: saves the palette and takes the config as the new copy.
    bool keepChanges();
    // Cancel's work: the config and the palette as they were when the window opened.
    void undoChanges();

    Shelves& m_shelves;
    // The config as it was when the window opened.
    Config m_opened;
    PaletteEditor& m_palette;
    QWidget* m_left;
    QWidget* m_right;
    QWidget* m_well;
    QTreeWidget* m_tree;
    QStackedWidget* m_stack;
    ShelfNodes* m_nodes = nullptr;
    QPushButton* m_before;
    QPushButton* m_after;
    QLabel* m_state;
    QPushButton* m_cancel;
    QPushButton* m_apply;
    QPushButton* m_done;
};
