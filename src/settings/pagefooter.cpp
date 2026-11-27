#include "settings/pagefooter.h"
#include "paint/bevel.h"
#include "palette/palette.h"

#include <QHBoxLayout>
#include <QPainter>
#include <QPushButton>
#include <QVBoxLayout>

#include <algorithm>

namespace {

// Photon's sizes, in its pixels.
constexpr int ruleHeight = 2;
constexpr int ruleToButtons = 5;
constexpr int buttonWidth = 60;
constexpr int buttonHeight = 25;
// A longer label widens its button, leaving what Remove's does each side.
constexpr int textMargin = 4;
constexpr int buttonGap = 2;
constexpr int buttonsRight = 2;
constexpr int buttonsBottom = 4;
constexpr int bodyToRule = 5;

} // namespace

PageFooter::PageFooter(const Palette& palette, QWidget* parent)
    : QWidget(parent)
    , m_palette(palette)
    , m_row(new QHBoxLayout(this))
{
    m_row->setContentsMargins(0, ruleHeight + ruleToButtons, buttonsRight, buttonsBottom);
    m_row->setSpacing(buttonGap);
    m_row->addStretch();
}

QPushButton* PageFooter::add(const QString& text)
{
    auto* button = new QPushButton(text, this);
    const int label = button->fontMetrics().horizontalAdvance(text);
    button->setFixedSize(std::max(buttonWidth, label + 2 * textMargin), buttonHeight);
    m_row->addWidget(button);
    return button;
}

void PageFooter::paintEvent(QPaintEvent*)
{
    QPainter p(this);
    paint::divider(p, QRect(0, 0, width(), ruleHeight), m_palette, Qt::Horizontal);
}

void layOutFooted(QWidget* page, QWidget* body, PageFooter* footer)
{
    auto* inset = new QVBoxLayout;
    inset->setContentsMargins(plainMargins + QMargins(0, 0, 0, bodyToRule));
    inset->addWidget(body);
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addLayout(inset, 1);
    layout->addWidget(footer);
}
