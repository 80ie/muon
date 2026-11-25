#pragma once

#include <QString>
#include <QWidget>

class LayoutPage;
class Panel;
class PaletteEditor;
class QLabel;
class QPushButton;
class QStackedWidget;
class QTreeWidget;
class QTreeWidgetItem;
struct Config;

// The settings window: the tree of shelves and palette beside the selected node's page, with
// Revert and Save for the palette. The pages edit what the panel draws from; the tree edits the
// shelf's order, and Add puts a New Item that a click on a type turns into an item.
class SettingsWindow : public QWidget {
    Q_OBJECT

public:
    SettingsWindow(Panel& panel, Config& config, PaletteEditor& palette);

protected:
    void showEvent(QShowEvent* event) override;
    void closeEvent(QCloseEvent* event) override;

private:
    LayoutPage* makeTree();
    QTreeWidgetItem* addNode(QTreeWidgetItem* parent, const QString& name, QWidget* page);
    // One node under the shelf for each placed item, with its page.
    void makeWidgetPages();
    QTreeWidgetItem* nodeOf(const QString& key) const;
    // The key of the first item after `node` under the shelf, empty if there is none.
    QString keyAfter(QTreeWidgetItem* node) const;
    void showName(const QString& key);
    void showCutOff();
    void showPage();
    void showEdge();
    void refreshState();
    // Puts a New Item before or after the selected node, or at the shelf's start or end.
    void addBeside(bool after);
    // Takes the New Item away once another node is selected.
    void dropNewItem();
    // The New Item becomes an item of `type`.
    void place(const QString& type);
    // The node `node` has been dropped on the shelf.
    void moved(QTreeWidgetItem* node);

    Panel& m_panel;
    Config& m_config;
    QString m_configPath;
    PaletteEditor& m_palette;
    QTreeWidget* m_tree;
    QStackedWidget* m_stack;
    QWidget* m_empty;
    QTreeWidgetItem* m_shelf = nullptr;
    QTreeWidgetItem* m_newItem = nullptr;
    QPushButton* m_before;
    QPushButton* m_after;
    QLabel* m_state;
    QPushButton* m_revert;
    QPushButton* m_save;
};
