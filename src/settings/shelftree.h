#pragma once

#include <QTreeWidget>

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
