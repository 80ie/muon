#include "settings/shelftree.h"
#include "palette/palette.h"
#include "sdk/section.h"

#include <QIcon>
#include <QPainter>
#include <QStackedWidget>
#include <QStyledItemDelegate>

#include <cstdlib>

namespace {

// Photon's sizes, in its pixels.
constexpr int rowPitch = 22;
constexpr int indent = 13;
// A row's band has this many rows of the pane above it and below it.
constexpr int bandAbove = 1;
constexpr int bandBelow = 2;
constexpr QSize iconSize(18, 17);
constexpr int iconLeft = 2;
constexpr int textGap = 2;
// The text sits this far above the middle of the band.
constexpr int textLift = 2;
// A triangle's width, which is odd.
constexpr int triangleWidth = 9;
// The triangle's color lies this far over the text's, a guide line's under the pane's.
constexpr int triangleShade = 50;
constexpr int guideShade = 20;
// How much of the triangle shows on the slanting edge of one that points right.
constexpr qreal edgeOpacity = 0.4;

// The part of the row `row` that the bar and the bands cover.
QRect bandOf(const QRect& row) { return row.adjusted(0, bandAbove, 0, -bandBelow); }

// A node and the page it shows. A drag writes a node's data out, which a page pointer cannot be.
struct Node : QTreeWidgetItem {
    explicit Node(QWidget* page)
        : page(page)
    {
    }

    QWidget* const page;
};

class NodeDelegate : public QStyledItemDelegate {
public:
    using QStyledItemDelegate::QStyledItemDelegate;

    QSize sizeHint(const QStyleOptionViewItem& option, const QModelIndex& index) const override
    {
        QSize size = QStyledItemDelegate::sizeHint(option, index);
        size.setHeight(lineHeight(rowPitch, option.font));
        return size;
    }

    // The icon and the text, in the cell the tree gives the node. The bar is the tree's, but a
    // drag's picture of a selected node has only this to draw it.
    void paint(
        QPainter* p, const QStyleOptionViewItem& option, const QModelIndex& index) const override
    {
        QStyleOptionViewItem opt = option;
        initStyleOption(&opt, index);
        const bool selected = opt.state & QStyle::State_Selected;
        if (selected)
            p->fillRect(bandOf(option.rect), opt.palette.color(QPalette::Highlight));
        int left = option.rect.left() + iconLeft;
        if (!opt.icon.isNull()) {
            const int top = option.rect.top() + (option.rect.height() - iconSize.height()) / 2;
            p->drawPixmap(left, top, opt.icon.pixmap(iconSize));
            left += iconSize.width() + textGap;
        }
        p->setPen(opt.palette.color(selected ? QPalette::HighlightedText : QPalette::Text));
        QRect text = bandOf(option.rect).translated(0, -textLift);
        text.setLeft(left);
        p->drawText(text, Qt::AlignVCenter | Qt::TextDontClip, opt.text);
    }
};

} // namespace

ShelfTree::ShelfTree(const Palette& palette, QWidget* parent)
    : QTreeWidget(parent)
    , m_palette(palette)
{
    setHeaderHidden(true);
    setIndentation(indent);
    setUniformRowHeights(true);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setItemDelegate(new NodeDelegate(this));
}

void ShelfTree::drawRow(
    QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const
{
    const bool selected = selectionModel()->isSelected(index);
    const QRect row(0, option.rect.top(), viewport()->width(), option.rect.height());
    const QRect band = bandOf(row);
    painter->fillRect(band, palette().color(selected ? QPalette::Highlight : QPalette::Midlight));
    if (selected && hasFocus()) {
        painter->setPen(m_palette.window);
        painter->drawRect(band.adjusted(0, 0, -1, -1));
    }
    QStyleOptionViewItem node = option;
    node.rect = visualRect(index);
    if (selected)
        node.state |= QStyle::State_Selected;
    itemDelegateForIndex(index)->paint(painter, node, index);
    paintBranches(*painter, row, index);
}

void ShelfTree::paintBranches(QPainter& p, const QRect& row, const QModelIndex& index) const
{
    const QColor line = shade(palette().color(QPalette::Base), -guideShade);
    int level = 0;
    for (QModelIndex up = index.parent(); up.isValid(); up = up.parent())
        ++level;
    for (int above = 0; above < level; ++above)
        p.fillRect(above * indent + indent / 2, row.top(), 1, row.height(), line);
    if (!model()->hasChildren(index))
        return;

    const QColor color = shade(palette().color(QPalette::Text), triangleShade);
    const int x = level * indent + indent / 2;
    const int y = bandOf(row).center().y();
    const int half = triangleWidth / 2;
    if (isExpanded(index)) {
        for (int i = 0; i <= half; ++i)
            p.fillRect(x - half + i, y - half / 2 + i, triangleWidth - 2 * i, 1, color);
        const int top = y + half / 2 + 1;
        p.fillRect(x, top, 1, row.bottom() + 1 - top, line);
        return;
    }
    // Pointing right, one column right of where it would be centered, and its slant a shade.
    for (int i = 0; i < triangleWidth; ++i) {
        const int solid = half - std::abs(i - half);
        p.fillRect(x - 1, y - half + i, solid, 1, color);
        p.setOpacity(edgeOpacity);
        p.fillRect(x - 1 + solid, y - half + i, 1, 1, color);
        p.setOpacity(1);
    }
}

QTreeWidgetItem* addNode(QTreeWidget& tree, QStackedWidget& stack, QTreeWidgetItem* parent,
    const QString& name, QWidget* page, const QString& icon)
{
    auto* node = new Node(page);
    node->setText(0, name);
    if (!icon.isEmpty())
        node->setIcon(0, QIcon(icon));
    node->setFlags(node->flags() & ~(Qt::ItemIsDragEnabled | Qt::ItemIsDropEnabled));
    if (parent)
        parent->addChild(node);
    else
        tree.addTopLevelItem(node);
    if (stack.indexOf(page) < 0)
        stack.addWidget(page);
    return node;
}

QWidget* pageOf(const QTreeWidgetItem* node) { return static_cast<const Node*>(node)->page; }
