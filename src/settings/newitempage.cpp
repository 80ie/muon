#include "settings/newitempage.h"
#include "paint/bevel.h"
#include "palette/palette.h"
#include "panel/shelves.h"
#include "settings/shelftree.h"
#include "widgets/catalog.h"

#include <QFileDialog>
#include <QLabel>
#include <QPainter>
#include <QPushButton>

using namespace Qt::StringLiterals;

namespace {

// The label's column is as wide as a Browse… button's cell, which goes under it.
constexpr int browseWidth = 74;
// The etch and the outline round the list.
constexpr int boxMargin = 2;
// The room to the pane's edge: Browse… leaves 4 at the right, a section's body 12 below.
constexpr int rightMargin = 4;
constexpr int bottomMargin = 12;
// Puts the label's text level with the first row's.
constexpr int labelTop = 3;
constexpr int browseGap = 3;

} // namespace

NewItemPage::NewItemPage(
    const Shelves& shelves, const Panel& panel, const Palette& palette, QWidget* parent)
    : Body(parent)
    , m_palette(palette)
    , m_types(new ShelfTree(palette, this))
{
    m_types->setFrameShape(QFrame::NoFrame);
    m_types->setRootIsDecorated(false);
    for (const QString& type : shelves.fitting(panel.side())) {
        auto* item = new QTreeWidgetItem(m_types, { panel.catalog().name(type) });
        item->setIcon(0, QIcon(panel.catalog().treeIcon(type)));
        item->setData(0, Qt::UserRole, type);
    }

    auto* box = new QVBoxLayout;
    box->setContentsMargins(boxMargin, boxMargin, boxMargin, boxMargin);
    box->addWidget(m_types);
    auto* label = new QLabel(u"New Type:"_s, this);
    label->setContentsMargins(0, labelTop, 0, 0);
    auto* browse = new QPushButton(u"Browse…"_s, this);
    browse->setFixedSize(browseWidth, controlHeight);
    auto* column = new QWidget(this);
    auto* stack = new QVBoxLayout(column);
    stack->setContentsMargins(0, 0, 0, 0);
    stack->setSpacing(browseGap);
    stack->addWidget(label);
    stack->addWidget(browse);
    stack->addStretch(1);
    QMargins margins = rows()->contentsMargins();
    margins.setRight(rightMargin);
    margins.setBottom(bottomMargin);
    rows()->setContentsMargins(margins);
    rows()->setLabelAlignment(Qt::AlignLeft | Qt::AlignTop);
    rows()->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
    rows()->addRow(column, box);

    connect(browse, &QPushButton::clicked, this, [this] {
        const QString file = QFileDialog::getOpenFileName(this, { }, { }, u"Plug-Ins (*.so)"_s);
        if (!file.isEmpty())
            emit browsed(file);
    });
    connect(m_types, &QTreeWidget::itemClicked, this, [this](const QTreeWidgetItem* item) {
        emit chosen(item->data(0, Qt::UserRole).toString());
    });
}

void NewItemPage::paintEvent(QPaintEvent*)
{
    QPainter p(this);
    const QRect box = m_types->geometry().adjusted(-boxMargin, -boxMargin, boxMargin, boxMargin);
    paint::etchedBox(p, box, m_palette);
}
