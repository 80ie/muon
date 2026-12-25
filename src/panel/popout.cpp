#include "panel/popout.h"
#include "palette/palette.h"
#include "panel/windowclass.h"
#include "widgets/shelfwidget.h"

#include <QCloseEvent>
#include <QContextMenuEvent>
#include <QGuiApplication>
#include <QPainter>

#include <algorithm>

namespace {

constexpr int margin = 4;
constexpr int settleMs = 500;

} // namespace

PopOut::PopOut(ShelfWidget& widget, const QString& title, int width, const Palette& palette)
    : m_palette(palette)
    , m_widget(widget)
{
    setWindowTitle(title);
    widget.setParent(this);
    widget.show();
    connect(&widget, &ShelfWidget::lengthChanged, this, &PopOut::fit);
    resize(width + 2 * margin, 0);
    fit();
    m_settle.setSingleShot(true);
    m_settle.setInterval(settleMs);
    connect(&m_settle, &QTimer::timeout, this, [this] { emit settled(pos()); });
}

// Qt has made the window by now and has yet to map it.
void PopOut::showEvent(QShowEvent*)
{
    setWindowClass(winId(), QGuiApplication::applicationName() + u'-' + m_widget.id());
}

void PopOut::closeEvent(QCloseEvent* event)
{
    event->ignore();
    emit closing();
}

void PopOut::contextMenuEvent(QContextMenuEvent* event)
{
    emit menuRequested(m_widget.mapFrom(this, event->pos()), event->globalPos());
}

// The frame's size is known only once the window manager has put it on, which moves the window.
void PopOut::moveEvent(QMoveEvent*)
{
    if (!isVisible())
        return;
    m_settle.start();
    const QRect frame = frameGeometry();
    if (!m_within || frame.size() == size())
        return;
    const QPoint at(
        std::max(m_within->left(), std::min(frame.x(), m_within->right() + 1 - frame.width())),
        std::max(m_within->top(), std::min(frame.y(), m_within->bottom() + 1 - frame.height())));
    m_within.reset();
    move(at);
}

void PopOut::resizeEvent(QResizeEvent*)
{
    m_widget.setGeometry(rect().adjusted(margin, margin, -margin, -margin));
    fit();
}

void PopOut::paintEvent(QPaintEvent*) { QPainter(this).fillRect(rect(), m_palette.tone(0)); }

void PopOut::fit()
{
    const int height = m_widget.heightForWidth(width() - 2 * margin) + 2 * margin;
    if (height != this->height())
        resize(width(), height);
}
