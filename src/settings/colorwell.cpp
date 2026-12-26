#include "settings/colorwell.h"
#include "paint/bevel.h"
#include "palette/palette.h"
#include "settings/colorselector.h"

#include <QMouseEvent>
#include <QPainter>

#include <algorithm>

namespace {

// Photon's sizes, in its pixels: the well with its etch, and its label this far after it.
constexpr QRect well(0, 0, 44, 22);
constexpr int labelSpace = 6;

} // namespace

ColorWell::ColorWell(const QString& label, const Palette& palette, QWidget* parent)
    : QWidget(parent)
    , m_label(label)
    , m_palette(palette)
{
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
}

void ColorWell::setColor(const QColor& color)
{
    m_color = color;
    update();
}

QSize ColorWell::sizeHint() const
{
    return { well.width() + labelSpace + fontMetrics().horizontalAdvance(m_label),
        std::max(well.height(), fontMetrics().height()) };
}

void ColorWell::paintEvent(QPaintEvent*)
{
    QPainter p(this);
    paint::swatch(p, well, m_palette, m_color);
    p.setPen(m_palette.ink);
    p.drawText(rect().adjusted(well.width() + labelSpace, 0, 0, 0), Qt::AlignVCenter, m_label);
}

void ColorWell::mousePressEvent(QMouseEvent* event)
{
    if (!well.contains(event->position().toPoint())
        || (event->button() != Qt::LeftButton && event->button() != Qt::RightButton))
        return;
    if (m_selector) {
        if (m_selector->isVisible()) {
            m_selector->raise();
            m_selector->activateWindow();
            return;
        }
        delete m_selector;
    }
    auto* selector = new ColorSelector(m_label, m_color, m_palette, this);
    m_selector = selector;
    selector->setAttribute(Qt::WA_DeleteOnClose);
    const QColor before = m_color;
    connect(selector, &ColorSelector::colorChanged, this, &ColorWell::change);
    connect(selector, &QDialog::rejected, this, [this, before] { change(before); });
    selector->show();
}

void ColorWell::change(const QColor& color)
{
    m_color = color;
    update();
    emit colorChanged(color);
}
