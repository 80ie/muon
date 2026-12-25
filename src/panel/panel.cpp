#include "panel/panel.h"
#include "paint/bevel.h"
#include "paint/font.h"
#include "palette/palette.h"
#include "widgets/catalog.h"
#include "widgets/shelfwidget.h"

#include <QContextMenuEvent>
#include <QGuiApplication>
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

} // namespace

Panel::Panel(const Palette& palette, const Catalog& catalog, Config& config, Lineup::Create create)
    : QWidget(nullptr, Qt::FramelessWindowHint | Qt::WindowDoesNotAcceptFocus)
    , m_palette(palette)
    , m_catalog(catalog)
    , m_lineup(palette, catalog, config, std::move(create), config.windowPositions, this)
    , m_dock(winId())
{
    setWindowTitle(u"muon"_s);
    setFont(paint::textFont());
    m_grip.setCursor(Qt::SplitHCursor);
    placeChildren();
    m_settle.setSingleShot(true);
    m_settle.setInterval(settleMs);
    connect(&m_settle, &QTimer::timeout, &m_lineup, &Lineup::paletteSettled);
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
    thickness = std::clamp(thickness, least, most);
    const bool changed = std::exchange(m_thickness, thickness) != thickness;
    place();
    if (changed)
        emit thicknessChanged();
}

void Panel::setRoom(const QRect& room)
{
    m_room = room;
    place();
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
    paint::frame(p, frameRect(), m_palette, isHorizontal(m_side) ? Qt::Horizontal : Qt::Vertical);
}

void Panel::resizeEvent(QResizeEvent*) { placeChildren(); }

// Presses on the frame land on m_grip, which passes them up unhandled.
void Panel::mousePressEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton && frameRect().contains(event->position().toPoint()))
        m_drag = Drag { event->globalPosition().toPoint(), m_thickness };
}

void Panel::mouseMoveEvent(QMouseEvent* event)
{
    if (!m_drag)
        return;
    const QPoint moved = event->globalPosition().toPoint() - m_drag->from;
    const int along = isHorizontal(m_side) ? moved.y() : moved.x();
    const bool nearEdge = m_side == Qt::LeftEdge || m_side == Qt::TopEdge;
    const int free = m_drag->thickness + (nearEdge ? along : -along);
    setThickness(m_standardIncrements ? standardThickness(free, m_side) : free);
}

void Panel::mouseReleaseEvent(QMouseEvent* event)
{
    if (event->button() != Qt::LeftButton || !m_drag)
        return;
    const bool resized = m_thickness != m_drag->thickness;
    m_drag.reset();
    if (resized)
        emit thicknessDragged(m_thickness);
}

// A right click on the frame, or on the lineup's face that no slot takes.
void Panel::contextMenuEvent(QContextMenuEvent* event) { showMenu({ }, { }, event->globalPos()); }

void Panel::showMenu(const QString& id, QPoint at, QPoint global)
{
    auto* menu = new QMenu(this);
    menu->setAttribute(Qt::WA_DeleteOnClose);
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
    menu->addAction(u"Quit"_s, this, &Panel::quitRequested);
    menu->popup(global);
}

QRect Panel::slotArea() const
{
    constexpr int ridge = paint::frameWidth;
    return rect().adjusted(m_side == Qt::RightEdge ? ridge : 0,
        m_side == Qt::BottomEdge ? ridge : 0, m_side == Qt::LeftEdge ? -ridge : 0,
        m_side == Qt::TopEdge ? -ridge : 0);
}

// What the slots leave, on the panel's inner side.
QRect Panel::frameRect() const
{
    const QRect area = slotArea();
    switch (m_side) {
    case Qt::LeftEdge:
        return rect().adjusted(area.width(), 0, 0, 0);
    case Qt::RightEdge:
        return rect().adjusted(0, 0, -area.width(), 0);
    case Qt::TopEdge:
        return rect().adjusted(0, area.height(), 0, 0);
    case Qt::BottomEdge:
        return rect().adjusted(0, 0, 0, -area.height());
    }
    Q_UNREACHABLE_RETURN({ });
}

void Panel::place()
{
    const QScreen* screen = QGuiApplication::primaryScreen();
    const QRect room = m_room.isNull() ? screen->geometry() : m_room;
    QRect docked = room;
    switch (m_side) {
    case Qt::LeftEdge:
        docked.setWidth(m_thickness);
        break;
    case Qt::RightEdge:
        docked.setLeft(room.right() + 1 - m_thickness);
        break;
    case Qt::TopEdge:
        docked.setHeight(m_thickness);
        break;
    case Qt::BottomEdge:
        docked.setTop(room.bottom() + 1 - m_thickness);
        break;
    }
    setGeometry(docked);
    // A hidden panel gets its resize event only once shown.
    placeChildren();
    const QTransform device = QTransform::fromScale(devicePixelRatio(), devicePixelRatio());
    m_dock.setStrut(m_side, device.mapRect(docked), device.mapRect(screen->virtualGeometry()));
}

void Panel::placeChildren()
{
    m_grip.setGeometry(frameRect());
    m_lineup.setGeometry(slotArea());
}
