#include "panel/panel.h"
#include "paint/bevel.h"
#include "paint/font.h"
#include "palette/palette.h"
#include "panel/layout.h"
#include "widgets/catalog.h"
#include "widgets/shelfwidget.h"

#include <QApplication>
#include <QContextMenuEvent>
#include <QMenu>
#include <QMouseEvent>
#include <QPainter>
#include <QScreen>
#include <QTransform>

#include <algorithm>
#include <utility>

using namespace Qt::StringLiterals;

namespace {

// An edited palette changes many times a second, and another program takes each color slowly.
constexpr int settleMs = 300;
// Photon's wait before a shelf that is out goes back.
constexpr int leaveMs = 250;
constexpr int slideMs = 120;

} // namespace

Panel::Panel(const Palette& palette, const Catalog& catalog, Config& config, Lineup::Create create)
    : QWidget(nullptr, Qt::FramelessWindowHint | Qt::WindowDoesNotAcceptFocus)
    , m_palette(palette)
    , m_catalog(catalog)
    , m_lineup(palette, catalog, config, std::move(create), config.windowPositions, this)
    , m_dock(winId())
    , m_layer(*this)
{
    setWindowTitle(u"muon"_s);
    // Never the active window, the only one Qt shows tooltips for otherwise.
    setAttribute(Qt::WA_AlwaysShowToolTips);
    setFont(paint::textFont());
    m_grip.setCursor(Qt::SplitHCursor);
    placeChildren();
    m_settle.setSingleShot(true);
    m_settle.setInterval(settleMs);
    connect(&m_settle, &QTimer::timeout, &m_lineup, &Lineup::paletteSettled);
    m_leave.setSingleShot(true);
    m_leave.setInterval(leaveMs);
    connect(&m_leave, &QTimer::timeout, this, [this] {
        // Qt does not tell of a pointer that goes off the shelf from the tray's window.
        if (held())
            m_leave.start();
        else
            slide(State::Closed);
    });
    m_slide.setDuration(slideMs);
    connect(&m_slide, &QVariantAnimation::valueChanged, this, [this](const QVariant& extent) {
        m_extent = extent.toInt();
        place();
    });
    connect(&m_lineup, &Lineup::arranged, this, &Panel::arranged);
    connect(&m_lineup, &Lineup::widgetsChanged, this, &Panel::widgetsChanged);
    connect(&m_lineup, &Lineup::cutOffChanged, this, &Panel::cutOffChanged);
    connect(&m_lineup, &Lineup::paddingChanged, this, &Panel::paddingChanged);
    connect(&m_lineup, &Lineup::collapsedChanged, this, &Panel::collapsedChanged);
    connect(&m_lineup, &Lineup::menuRequested, this, &Panel::showMenu);
}

void Panel::makeMissing() { m_lineup.makeMissing(); }

QString Panel::name(QStringView id) const { return m_lineup.name(id); }

void Panel::arrange(const QStringList& order, const QStringList& poppedOut)
{
    m_lineup.arrange(order, poppedOut);
}

void Panel::setSide(Qt::Edge side)
{
    m_side = side;
    m_grip.setCursor(isHorizontal(side) ? Qt::SplitVCursor : Qt::SplitHCursor);
    m_lineup.setSide(side);
    // The new edge has limits of its own.
    setThickness(m_thickness);
    update();
}

void Panel::setThickness(int thickness)
{
    const auto [least, most] = thicknessLimits(m_side);
    become(m_state, std::clamp(thickness, least, most));
}

void Panel::setOpen(bool open) { become(open ? State::Open : State::Closed, m_thickness); }

void Panel::setAutoHide(bool on)
{
    m_autoHide = on;
    if (!on) {
        setOpen(true);
    } else if (!isVisible()) {
        setOpen(false);
    } else if (isOpen()) {
        // The pointer may be on it, at its menu, so it goes as if the pointer had just left.
        become(State::Out, m_thickness);
        raise();
        m_leave.start();
    }
}

int Panel::thickness() const { return isOpen() ? m_thickness : closedThickness; }

void Panel::become(State state, int thickness)
{
    const int before = this->thickness();
    m_state = state;
    m_thickness = thickness;
    m_slide.stop();
    m_extent = state == State::Closed ? closedThickness : thickness;
    place();
    if (this->thickness() != before)
        emit thicknessChanged();
}

void Panel::slide(State to)
{
    if (isOpen() || m_state == to)
        return;
    m_state = to;
    m_slide.stop();
    m_slide.setStartValue(m_extent);
    m_slide.setEndValue(to == State::Out ? m_thickness : closedThickness);
    m_slide.start();
    if (to == State::Out)
        raise();
}

bool Panel::held() const
{
    // A layer surface is not told where the pointer is once it has left.
    return QApplication::activePopupWidget() || QGuiApplication::mouseButtons() != Qt::NoButton
        || (!m_layer.active() && geometry().contains(QCursor::pos()));
}

void Panel::setShelves(const QMargins& shelves, Qt::Orientation corners)
{
    m_shelves = shelves;
    m_corners = corners;
    place();
    update();
}

void Panel::setSpacing(int spacing) { m_lineup.setSpacing(spacing); }

void Panel::setPadding(const QString& id, int padding)
{
    m_lineup.holder(id).setPadding(id, padding);
}

void Panel::setTitlebar(const QString& id, bool on) { m_lineup.holder(id).setTitlebar(id, on); }

void Panel::setCollapsed(const QString& id, bool collapsed)
{
    m_lineup.holder(id).setCollapsed(id, collapsed);
}

void Panel::setWorkspaceFont(const paint::FontChoice& font) { m_lineup.setWorkspaceFont(font); }

void Panel::paletteChanged()
{
    update();
    m_lineup.paletteChanged();
    m_settle.start();
}

QStringList Panel::order() const { return m_lineup.order(); }

QStringList Panel::keys() const { return m_lineup.keys(); }

ShelfWidget* Panel::widget(const QString& id) const { return m_lineup.holder(id).widget(id); }

QStringList Panel::poppedOut() const { return m_lineup.poppedOut(); }

void Panel::put(const QString& id, const QString& before)
{
    m_lineup.holder(keys().contains(id) ? id : before).put(id, before);
}

void Panel::remove(const QString& id) { m_lineup.holder(id).remove(id); }

void Panel::popOut(const QString& id) { m_lineup.holder(id).popOut(id); }

void Panel::dock(const QString& id) { m_lineup.holder(id).dock(id); }

void Panel::retitle(const QString& id)
{
    m_lineup.holder(id).retitle(id);
    emit renamed(id);
}

void Panel::paintEvent(QPaintEvent*)
{
    QPainter p(this);
    p.fillRect(rect(), m_palette.tone(0));
    const QRect ridge = frameRect();
    paint::frame(p, ridge, m_palette, orientation(m_side));
    if (hasCorners())
        return;
    for (const auto& [end, thickness] : neighbors())
        if (thickness > closedThickness)
            paint::mitre(p, strip(ridge, end, paint::frameWidth), m_palette, m_side | end);
}

void Panel::resizeEvent(QResizeEvent*) { placeChildren(); }

void Panel::enterEvent(QEnterEvent*)
{
    m_leave.stop();
    if (m_autoHide)
        slide(State::Out);
}

void Panel::leaveEvent(QEvent*)
{
    if (m_state == State::Out)
        m_leave.start();
}

// Presses on the frame land on m_grip, which passes them up unhandled.
void Panel::mousePressEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton && frameRect().contains(event->position().toPoint()))
        m_drag = Drag { event->globalPosition().toPoint(), m_state, m_extent, m_thickness };
}

void Panel::mouseMoveEvent(QMouseEvent* event)
{
    if (!m_drag)
        return;
    const QPoint moved = event->globalPosition().toPoint() - m_drag->from;
    m_drag->moved = m_drag->moved || moved.manhattanLength() >= QApplication::startDragDistance();
    if (!m_drag->moved)
        return;
    const int along = isHorizontal(m_side) ? moved.y() : moved.x();
    const bool nearEdge = m_side == Qt::LeftEdge || m_side == Qt::TopEdge;
    // A layer surface tells no global positions but its own, from a corner that the far edges move.
    const int before = m_layer.active() && !nearEdge ? m_extent : m_drag->extent;
    const int free = before + (nearEdge ? along : -along);
    const int dragged = draggedThickness(free, m_side, m_standardIncrements);
    if (dragged == closedThickness)
        become(State::Closed, m_drag->thickness);
    else
        become(m_drag->state == State::Out ? State::Out : State::Open, dragged);
}

void Panel::mouseReleaseEvent(QMouseEvent* event)
{
    if (event->button() != Qt::LeftButton || !m_drag)
        return;
    const bool moved = m_drag->moved;
    m_drag.reset();
    if (moved)
        emit thicknessDragged(m_thickness);
    else
        toggle();
}

// A right click on the frame, or on the lineup's face that no slot takes.
void Panel::contextMenuEvent(QContextMenuEvent* event) { showMenu({ }, { }, event->globalPos()); }

void Panel::showMenu(const QString& id, QPoint at, QPoint global)
{
    auto* menu = new QMenu(this);
    menu->setAttribute(Qt::WA_DeleteOnClose);
    menu->setFont(font());
    menu->addAction(u"Settings…"_s, this, [this, id] { emit settingsRequested(id); });
    if (ShelfWidget* widget = this->widget(id)) {
        if (poppedOut().contains(id))
            menu->addAction(u"Dock"_s, this, [this, id] { dock(id); });
        else
            menu->addAction(u"Pop out"_s, this, [this, id] { popOut(id); });
        menu->addAction(u"Remove"_s, this, [this, id] { remove(id); });
        menu->addSeparator();
        const qsizetype before = menu->actions().size();
        widget->addMenuEntries(*menu, at);
        if (menu->actions().size() > before)
            menu->addSeparator();
    } else {
        menu->addSeparator();
    }
    if (!poppedOut().contains(id)) {
        QAction* autoHide = menu->addAction(u"Auto Hide"_s, this, &Panel::setAutoHide);
        autoHide->setCheckable(true);
        autoHide->setChecked(autoHides());
    }
    menu->addAction(u"Quit"_s, this, &Panel::quitRequested);
    menu->popup(global);
}

std::array<Panel::Neighbor, 2> Panel::neighbors() const
{
    if (isHorizontal(m_side))
        return { { { Qt::LeftEdge, m_shelves.left() }, { Qt::RightEdge, m_shelves.right() } } };
    return { { { Qt::TopEdge, m_shelves.top() }, { Qt::BottomEdge, m_shelves.bottom() } } };
}

// The ridge, on the panel's inner side, which the slots leave free.
QRect Panel::frameRect() const { return strip(rect(), opposite(m_side), paint::frameWidth); }

void Panel::place()
{
    QScreen* screen = QGuiApplication::primaryScreen();
    // Qt's stand-in while every output is off, as with a laptop's lid shut.
    if (screen->geometry().isEmpty())
        return;
    const QRect edge = shelfRoom(m_side, screen->geometry(), m_shelves, m_corners);
    const QRect shown = strip(edge, m_side, m_extent);
    const QRect kept = strip(edge, m_side, thickness());
    setGeometry(shown);
    // A hidden panel gets its resize event only once shown.
    placeChildren();
    const QTransform device = QTransform::fromScale(devicePixelRatio(), devicePixelRatio());
    m_dock.setStrut(m_side, device.mapRect(kept), device.mapRect(screen->virtualGeometry()));
    m_layer.place(m_side, shown, thickness(), screen);
}

void Panel::placeChildren()
{
    const QRect ridge = frameRect();
    m_grip.setGeometry(ridge);
    // Closed, the items lie past the screen's edge as thick as ever instead of being hidden, as
    // programs look for the tray whether it shows or not.
    const Qt::Edge desktop = opposite(m_side);
    m_lineup.setGeometry(beside(strip(rect(), desktop, m_thickness), desktop, paint::frameWidth));
    // With the corners, its neighbors stand over the ends of this ridge. Which window is above is
    // up to the window manager, so the ends are cut out.
    QRegion ends;
    if (hasCorners() && isOpen())
        for (const auto& [end, thickness] : neighbors())
            ends += strip(ridge, end, thickness);
    if (ends.isEmpty())
        clearMask();
    else
        setMask(QRegion(rect()) - ends);
}
