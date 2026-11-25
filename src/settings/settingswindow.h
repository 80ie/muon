#pragma once

#include <QWidget>

class Panel;
class PaletteEditor;
class QLabel;
class QPushButton;
class QStackedWidget;
class QTreeWidget;
class QTreeWidgetItem;
struct Config;

// The settings window: the tree of shelves and palette beside the page of the selected node, and
// under them whether the palette has unsaved changes, with Revert and Save. The pages edit the
// objects the panel draws from.
class SettingsWindow : public QWidget {
    Q_OBJECT

public:
    SettingsWindow(Panel& panel, Config& config, PaletteEditor& palette);

protected:
    void showEvent(QShowEvent* event) override;
    void closeEvent(QCloseEvent* event) override;

private:
    QTreeWidgetItem* addNode(QTreeWidgetItem* parent, const QString& name, QWidget* page);
    // One node under the shelf for each placed item, with its page if it has one.
    void makeWidgetPages();
    void showPage();
    void showEdge();
    void refreshState();

    Panel& m_panel;
    PaletteEditor& m_palette;
    QTreeWidget* m_tree;
    QStackedWidget* m_stack;
    QWidget* m_empty;
    QTreeWidgetItem* m_shelf = nullptr;
    QLabel* m_state;
    QPushButton* m_revert;
    QPushButton* m_save;
};
