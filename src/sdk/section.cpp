#include "sdk/section.h"
#include "paint/bevel.h"
#include "palette/palette.h"

#include <QCheckBox>
#include <QPainter>

namespace {

constexpr int dividerHeight = 2;
constexpr int titleIndent = 3;
constexpr int titleBaseline = 12;
constexpr int ruleWidth = 2;
constexpr int rowGap = 3;
constexpr int bodyIndent = 10;
constexpr int bodyTop = 2;
constexpr int checkHeight = 24;

} // namespace

Section::Section(const QString& title, const Palette& palette, QWidget* parent)
    : QWidget(parent)
    , m_title(title)
    , m_palette(palette)
    , m_body(new QVBoxLayout(this))
{
    m_body->setContentsMargins(0, 0, 0, 12);
    setInsets(15, 15, 13);
    m_body->setSpacing(3);
    m_body->setAlignment(Qt::AlignTop);
}

void Section::setInsets(int left, int top, int right)
{
    m_body->setContentsMargins(
        left, dividerHeight + paint::stripHeight + top, right, m_body->contentsMargins().bottom());
}

void Section::paintEvent(QPaintEvent*)
{
    QPainter p(this);
    paint::divider(p, QRect(0, 0, width(), dividerHeight), m_palette, Qt::Horizontal);
    // A strip's rect holds the pane's bevel columns, which lie outside a section.
    paint::strip(p, QRect(-1, dividerHeight, width() + 2, paint::stripHeight), m_palette);
    p.setPen(m_palette.ink);
    p.drawText(titleIndent, dividerHeight + titleBaseline, m_title);
}

Sections::Sections(const Palette& palette, QWidget* parent)
    : QWidget(parent)
    , m_palette(palette)
    , m_row(new QHBoxLayout(this))
{
    m_row->setContentsMargins(0, 0, 0, 0);
    m_row->setSpacing(ruleWidth);
}

void Sections::add(Section* section, int stretch) { m_row->addWidget(section, stretch); }

void Sections::paintEvent(QPaintEvent*)
{
    QPainter p(this);
    for (int i = 1; i < m_row->count(); ++i) {
        const int x = m_row->itemAt(i)->geometry().left() - ruleWidth;
        paint::divider(p, QRect(x, 0, ruleWidth, height()), m_palette, Qt::Vertical);
        // Across the rule the divider above the strips is dark in both columns.
        p.fillRect(x + 1, 0, 1, 1, shade(m_palette.face, -m_palette.button));
    }
}

Rows::Rows(QWidget* parent)
    : QFormLayout(parent)
{
    setContentsMargins(0, 0, 0, 0);
    setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);
    setFormAlignment(Qt::AlignLeft | Qt::AlignTop);
    setFieldGrowthPolicy(QFormLayout::FieldsStayAtSizeHint);
    setHorizontalSpacing(labelGap);
    setVerticalSpacing(rowGap);
}

void Rows::add(const QString& label, QWidget* field)
{
    field->setMinimumHeight(controlHeight);
    addRow(label, field);
}

void Rows::add(QCheckBox* box)
{
    box->setMinimumHeight(checkHeight);
    addRow(box);
}

Body::Body(QWidget* parent)
    : QWidget(parent)
    , m_rows(new Rows(this))
{
    m_rows->setContentsMargins(bodyIndent, bodyTop, 0, 0);
    m_rows->setLabelAlignment(Qt::AlignLeft | Qt::AlignVCenter);
}
