#include "settings/newitempage.h"
#include "paint/bevel.h"
#include "palette/palette.h"
#include "panel/config.h"
#include "panel/panel.h"
#include "settings/shelftree.h"
#include "widgets/catalog.h"

#include <QLabel>
#include <QPainter>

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

} // namespace

NewItemPage::NewItemPage(
    const Panel& panel, const Config& config, const Palette& palette, QWidget* parent)
    : Body(parent)
    , m_palette(palette)
    , m_types(new ShelfTree(palette, this))
{
    QStringList placed;
    for (const QString& key : panel.order())
        placed.append(config.typeOf(key));
    m_types->setFrameShape(QFrame::NoFrame);
    m_types->setRootIsDecorated(false);
    for (const QString& type : panel.catalog().fitting(u"side", panel.offered(), placed)) {
        auto* item = new QTreeWidgetItem(m_types, { panel.catalog().name(type) });
        item->setIcon(0, QIcon(panel.catalog().treeIcon(type)));
        item->setData(0, Qt::UserRole, type);
    }

    auto* box = new QVBoxLayout;
    box->setContentsMargins(boxMargin, boxMargin, boxMargin, boxMargin);
    box->addWidget(m_types);
    auto* label = new QLabel(u"New Type:"_s, this);
    label->setAlignment(Qt::AlignLeft | Qt::AlignTop);
    label->setMinimumWidth(browseWidth);
    label->setContentsMargins(0, labelTop, 0, 0);
    QMargins margins = rows()->contentsMargins();
    margins.setRight(rightMargin);
    margins.setBottom(bottomMargin);
    rows()->setContentsMargins(margins);
    rows()->setLabelAlignment(Qt::AlignLeft | Qt::AlignTop);
    rows()->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
    rows()->addRow(label, box);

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
