#pragma once

#include <QTreeWidget>

class QStackedWidget;
struct Palette;

// Photon's tree: one column of rows 22 px apart, each with its icon and text, filled triangles on
// the nodes that open, and a line down from an open node to its last descendant.
class ShelfTree : public QTreeWidget {
public:
    ShelfTree(const Palette& palette, QWidget* parent);

protected:
    void drawRow(QPainter* painter, const QStyleOptionViewItem& option,
        const QModelIndex& index) const override;

private:
    // The guide lines of the levels above `index` and its own triangle, in the row `row`.
    void paintBranches(QPainter& p, const QRect& row, const QModelIndex& index) const;

    const Palette& m_palette;
};

// A node under `parent`, or at the top, of `tree`, showing `page`, which joins `stack` if it is not
// there, with the icon at the resource `icon` if there is one. It takes no drag and no drop.
QTreeWidgetItem* addNode(QTreeWidget& tree, QStackedWidget& stack, QTreeWidgetItem* parent,
    const QString& name, QWidget* page, const QString& icon = { });
// The page of a node that addNode made.
QWidget* pageOf(const QTreeWidgetItem* node);
