#include "settings/dropper.h"
#include "paint/bevel.h"

#include <QGuiApplication>
#include <QIcon>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QScreen>

using namespace Qt::StringLiterals;

namespace {

constexpr QSize iconSize(16, 16);

// The screen's pixel at `global`, or an invalid color where it cannot be read.
QColor screenPixel(QPoint global)
{
    QScreen* screen = QGuiApplication::screenAt(global);
    const QPoint at = screen ? global - screen->geometry().topLeft() : QPoint();
    const QImage image = screen ? screen->grabWindow(0, at.x(), at.y(), 1, 1).toImage() : QImage();
    if (image.isNull()) {
        qWarning("cannot read the screen at %d,%d", global.x(), global.y());
        return { };
    }
    return image.pixelColor(0, 0);
}

} // namespace

Dropper::Dropper(const Palette& palette, QWidget* parent)
    : QWidget(parent)
    , m_palette(palette)
{
}

void Dropper::paintEvent(QPaintEvent*)
{
    QPainter p(this);
    if (m_picking)
        paint::rim(p, rect(), m_palette);
    else
        paint::pane(p, rect(), m_palette);
    QRect icon(QPoint(), iconSize);
    icon.moveCenter(rect().center());
    QIcon::fromTheme(u"color-picker"_s).paint(&p, icon);
}

void Dropper::mousePressEvent(QMouseEvent* event)
{
    if (m_picking) {
        const QColor color = screenPixel(event->globalPosition().toPoint());
        stop();
        if (color.isValid())
            emit picked(QColor(color.rgb()));
    } else if (event->button() == Qt::LeftButton) {
        m_picking = true;
        grabMouse(Qt::CrossCursor);
        grabKeyboard();
        update();
    }
}

void Dropper::keyPressEvent(QKeyEvent* event)
{
    if (m_picking && event->key() == Qt::Key_Escape)
        stop();
    else
        QWidget::keyPressEvent(event);
}

void Dropper::stop()
{
    m_picking = false;
    releaseMouse();
    releaseKeyboard();
    update();
}
