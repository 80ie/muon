#include "widgets/worldview.h"
#include "paint/bevel.h"
#include "palette/palette.h"
#include "widgets/itemstore.h"
#include "widgets/worldpaint.h"
#include "x11/client.h"
#include "x11/connection.h"
#include "x11/fvwmpager.h"
#include "x11/windowmodel.h"

#include <QGuiApplication>
#include <QMouseEvent>
#include <QPainter>
#include <QScreen>

#include <algorithm>
#include <utility>

#include <xcb/xcb.h>

using namespace Qt::StringLiterals;

namespace {

// FvwmPager's MoveThreshold: a middle press that moves less is a click.
constexpr int dragThreshold = 3;

QString framesKey(WorldFrames frames)
{
    switch (frames) {
    case WorldFrames::Always:
        return u"always"_s;
    case WorldFrames::Never:
        return u"never"_s;
    case WorldFrames::BySize:
        break;
    }
    return u"size"_s;
}

void writeSettings(ItemStore& store, const WorldViewSettings& settings)
{
    QVariantMap values { { u"pager"_s, settings.pager }, { u"currentDesk"_s, settings.currentDesk },
        { u"icons"_s, settings.icons }, { u"frames"_s, framesKey(settings.frames) } };
    if (settings.deskHeight)
        values.insert(u"deskHeight"_s, *settings.deskHeight);
    else
        store.remove({ u"deskHeight"_s });
    store.set(values);
}

} // namespace

WorldViewSettings readWorldViewSettings(const ItemStore& store)
{
    WorldViewSettings settings;
    settings.pager = store.flag(u"pager"_s).value_or(settings.pager);
    settings.currentDesk = store.flag(u"currentDesk"_s).value_or(settings.currentDesk);
    settings.deskHeight = store.integer(u"deskHeight"_s, 1);
    settings.icons = store.flag(u"icons"_s).value_or(settings.icons);
    const QString frames = store.value(u"frames"_s, u"size"_s).toString();
    if (frames == u"always"_s)
        settings.frames = WorldFrames::Always;
    else if (frames == u"never"_s)
        settings.frames = WorldFrames::Never;
    return settings;
}

WorldView::WorldView(
    const Palette& palette, ItemStore* store, WindowModel* windows, QWidget* parent)
    : ShelfWidget(parent)
    , m_palette(palette)
    , m_store(store)
    , m_settings(readWorldViewSettings(*store))
    , m_windows(windows)
    , m_screen(QGuiApplication::primaryScreen()->virtualSize())
{
    connect(QGuiApplication::primaryScreen(), &QScreen::virtualGeometryChanged, this,
        [this](const QRect& geometry) { setScreen(geometry.size()); });
    connect(&m_fvwm, &FvwmCommands::failed, this, [this](const QByteArray& why) {
        if (!m_pager || !m_pager->launchFailed(why))
            qWarning("worldview: %s", why.constData());
    });
    if (!windows)
        return;
    m_world = windows->world();
    connect(windows, &WindowModel::worldChanged, this, [this] { setWorld(m_windows->world()); });
    connect(windows, &WindowModel::changed, this, [this] {
        loadIcons(true);
        update();
    });
    loadIcons(true);
    if (m_settings.pager)
        startPager();
}

WorldView::~WorldView() = default;

QString WorldView::id() const { return u"worldview"_s; }

int WorldView::heightForWidth(int width) const
{
    if (!m_settings.pager)
        return worldLayout(width, m_world.grid, m_world.page).height;
    const int label = pagerLabelHeight(font(), devicePixelRatio());
    const int inside = width - 2 * (pagerWellMargin + pagerWellInset);
    return pagerSize(inside, m_screen, label, m_settings).height() + 2 * pagerWellInset;
}

void WorldView::setSettings(const WorldViewSettings& settings)
{
    const bool pagerChanged = settings.pager != m_settings.pager;
    const bool iconsChanged = pagerChanged || settings.icons != m_settings.icons;
    m_settings = settings;
    if (iconsChanged)
        loadIcons(true);
    emit lengthChanged();
    update();
    writeSettings(*m_store, settings);
    if (!m_windows)
        return;
    if (pagerChanged) {
        if (settings.pager)
            startPager();
        else
            m_pager.reset();
    } else if (m_pager) {
        m_pager->relaunch();
    }
}

void WorldView::setWorld(const World& world)
{
    const bool regrid = world.grid != m_world.grid;
    m_world = world;
    if (m_settings.pager)
        return;
    loadIcons(false);
    if (regrid)
        emit lengthChanged();
    update();
}

void WorldView::loadIcons(bool all)
{
    if (!m_windows || m_settings.pager || !m_settings.icons) {
        m_icons.clear();
        return;
    }
    const qreal ratio = devicePixelRatio();
    const int side = qRound(16 * ratio);
    QHash<quint32, QImage> icons;
    for (const WorldWindow& window : m_world.windows) {
        const auto known = m_icons.constFind(window.window);
        if (!all && known != m_icons.cend()) {
            icons.insert(window.window, *known);
            continue;
        }
        const auto client = std::ranges::find(m_windows->clients(), window.window, &Client::window);
        if (client == m_windows->clients().end())
            continue;
        QImage icon = iconImage(*client, QSize(side, side), false);
        icon.setDevicePixelRatio(ratio);
        icons.insert(window.window, icon);
    }
    m_icons = std::move(icons);
}

void WorldView::setScreen(QSize size)
{
    m_screen = size;
    emit lengthChanged();
}

void WorldView::paletteSettled()
{
    if (m_pager)
        m_pager->recolor();
}

void WorldView::paintEvent(QPaintEvent*)
{
    QPainter p(this);
    if (!m_settings.pager) {
        std::optional<WorldLift> lift;
        if (m_grab && m_grab->dragging)
            lift = WorldLift { m_grab->window, m_grab->pointer - m_grab->pressed };
        paintWorld(p, rect(), m_palette, m_world, worldLayout(width(), m_world.grid, m_world.page),
            m_settings.frames, m_icons, lift);
        return;
    }
    p.fillRect(rect(), m_palette.tone(0));
    paint::trough(p, rect().adjusted(pagerWellMargin, 0, -pagerWellMargin, 0), m_palette);
}

void WorldView::resizeEvent(QResizeEvent*)
{
    if (m_pager)
        m_pager->setGeometry(pagerArea(size()));
}

void WorldView::mousePressEvent(QMouseEvent* event)
{
    event->ignore();
    if (m_settings.pager || !m_windows)
        return;
    const WorldLayout layout = worldLayout(width(), m_world.grid, m_world.page);
    const QPoint at = event->position().toPoint();
    if (event->button() == Qt::LeftButton) {
        if (const std::optional<QPoint> page = worldPageAt(layout, at)) {
            m_fvwm.send({ u"GotoPage %1 %2"_s.arg(page->x()).arg(page->y()) });
            event->accept();
        }
    } else if (event->button() == Qt::MiddleButton && showsWindows(layout, m_settings.frames)) {
        if (const std::optional<WorldWindow> window = worldWindowAt(layout, m_world.windows, at)) {
            m_grab = Grab { window->window, at, at };
            event->accept();
        }
    }
}

void WorldView::mouseMoveEvent(QMouseEvent* event)
{
    if (!m_grab)
        return;
    const QPoint at = event->position().toPoint();
    if (!rect().contains(at)) {
        handOff();
        return;
    }
    const QPoint moved = at - m_grab->pressed;
    m_grab->pointer = at;
    m_grab->dragging
        = m_grab->dragging || qAbs(moved.x()) >= dragThreshold || qAbs(moved.y()) >= dragThreshold;
    if (m_grab->dragging)
        update();
}

// fvwm's Move keeps the window in the working area of the page it lands on, clear of the shelf.
void WorldView::mouseReleaseEvent(QMouseEvent* event)
{
    if (!m_grab || event->button() != Qt::MiddleButton)
        return;
    const Grab grab = *std::exchange(m_grab, std::nullopt);
    const QString window = u"WindowId 0x%1 "_s.arg(grab.window, 0, 16);
    if (!grab.dragging) {
        m_fvwm.send({ window + u"FlipFocus NoWarp"_s });
        return;
    }
    update();
    const WorldLayout layout = worldLayout(width(), m_world.grid, m_world.page);
    const QPoint at = event->position().toPoint();
    if (!layout.grid.contains(at))
        return;
    const QPoint by = worldPoint(layout, at) - worldPoint(layout, grab.pressed);
    m_fvwm.send(
        { window + QString::asprintf("Move w%+dp w%+dp", by.x(), by.y()), window + u"Raise"_s });
}

// The press gave muon the pointer, as an implicit grab, and fvwm's interactive move needs it. So
// FvwmPager calls XUngrabPointer before its Move Pointer.
void WorldView::handOff()
{
    xcb_connection_t* connection = m_windows->connection().xcb();
    xcb_ungrab_pointer(connection, XCB_CURRENT_TIME);
    xcb_flush(connection);
    const QString window = u"WindowId 0x%1 "_s.arg(m_grab->window, 0, 16);
    m_fvwm.send({ window + u"Raise"_s, window + u"Move Pointer"_s });
    m_grab.reset();
    update();
}

void WorldView::startPager()
{
    m_pager = std::make_unique<FvwmPager>(*m_windows, m_palette, m_settings, m_fvwm, this);
    m_pager->setGeometry(pagerArea(size()));
    m_pager->show();
}
