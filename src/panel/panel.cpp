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

Panel::Panel(const Palette& palette, const Catalog& catalog, const Config& config,
    QStringList offered, Lineup::Create create)
    : QWidget(nullptr, Qt::FramelessWindowHint | Qt::WindowDoesNotAcceptFocus)
    , m_palette(palette)
    , m_catalog(catalog)
    , m_config(config)
    , m_offered(std::move(offered))
    , m_lineup(palette, catalog, config, std::move(create), m_windowPositions, this)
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
    connect(QGuiApplication::primaryScreen(), &QScreen::geometryChanged, this,
        [this] { place(width()); });
}

QStringList Panel::fitting() const
{
    QStringList placed;
    for (const QString& key : keys())
        placed.append(m_config.typeOf(key));
    return m_catalog.fitting(shelfKind(m_side), m_offered, placed);
}

void Panel::setOffered(QStringList offered)
{
    m_offered = std::move(offered);
    m_lineup.makeMissing();
}

QString Panel::name(QStringView id) const { return m_lineup.name(id); }

void Panel::arrange(const QStringList& order, const QStringList& poppedOut)
{
    m_lineup.arrange(order, poppedOut);
}

void Panel::setWindowPositions(const std::map<QString, QPoint>& positions)
{
    m_windowPositions = positions;
}

void Panel::setSide(Qt::Edge side)
{
    m_side = side;
    m_lineup.setSide(side);
    place(width());
    update();
}

void Panel::setWidth(int width) { place(width); }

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
    paint::frame(p, frameRect(), m_palette);
}

void Panel::resizeEvent(QResizeEvent*) { placeChildren(); }

// Presses on the frame land on m_grip, which passes them up unhandled.
void Panel::mousePressEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton && frameRect().contains(event->position().toPoint()))
        m_drag = Drag { qRound(event->globalPosition().x()), width() };
}

void Panel::mouseMoveEvent(QMouseEvent* event)
{
    if (!m_drag)
        return;
    const int moved = qRound(event->globalPosition().x()) - m_drag->fromX;
    place(m_drag->width + (m_side == Qt::RightEdge ? -moved : moved));
}

void Panel::mouseReleaseEvent(QMouseEvent* event)
{
    if (event->button() != Qt::LeftButton || !m_drag)
        return;
    const bool resized = width() != m_drag->width;
    m_drag.reset();
    if (resized)
        emit widthDragged(width());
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
    return rect().adjusted(m_side == Qt::RightEdge ? paint::frameWidth : 0, 0,
        m_side == Qt::LeftEdge ? -paint::frameWidth : 0, 0);
}

QRect Panel::frameRect() const
{
    const int x = m_side == Qt::RightEdge ? 0 : width() - paint::frameWidth;
    return QRect(x, 0, paint::frameWidth, height());
}

void Panel::place(int width)
{
    const QScreen* screen = QGuiApplication::primaryScreen();
    const QRect bounds = screen->geometry();
    width = std::clamp(width, narrowestPanel, widestPanel);
    const int x = m_side == Qt::LeftEdge ? bounds.left() : bounds.right() + 1 - width;
    const QRect docked(x, bounds.top(), width, bounds.height());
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
