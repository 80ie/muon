#include "widgets/separator.h"
#include "paint/bevel.h"

#include <QPainter>

using namespace Qt::StringLiterals;

Separator::Separator(const Palette& palette, QWidget* parent)
    : ShelfWidget(parent)
    , m_palette(palette)
{
}

QString Separator::id() const { return u"separator"_s; }

void Separator::setSide(Qt::Edge side)
{
    m_side = side;
    update();
}

void Separator::paintEvent(QPaintEvent*)
{
    QPainter p(this);
    paint::separator(p, rect(), m_palette, m_side);
}
