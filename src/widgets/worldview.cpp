#include "widgets/worldview.h"
#include "paint/bevel.h"
#include "palette/palette.h"
#include "sdk/section.h"
#include "widgets/foreignslot.h"
#include "widgets/itemstore.h"
#include "widgets/worldpaint.h"
#include "x11/client.h"
#include "x11/connection.h"
#include "x11/windowmodel.h"

#include <QButtonGroup>
#include <QCheckBox>
#include <QComboBox>
#include <QFontInfo>
#include <QFontMetrics>
#include <QGuiApplication>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QRadioButton>
#include <QScreen>
#include <QSpinBox>
#include <QStandardPaths>
#include <QVBoxLayout>
#include <QtMath>

#include <algorithm>
#include <array>
#include <utility>

#include <xcb/xcb.h>

using namespace Qt::StringLiterals;

namespace {

constexpr QLatin1StringView alias = "JianWorldView"_L1;
// Far above the numbers configs give their own colorsets.
constexpr int deskColorset = 300;
constexpr int hilightColorset = 301;
constexpr int windowColorset = 302;
constexpr int focusColorset = 303;
// FvwmPager's label bar is the font's height and a pixel either side.
constexpr int labelPadding = 2;
constexpr int settleMs = 50;
// How long a pager that was started has to show its window.
constexpr int deadlineMs = 5000;
constexpr int retryMs = 500;
constexpr int retries = 20;
// The well stands in from the widget's sides, and the pager in from the well's edges.
constexpr int wellMargin = 6;
constexpr int wellInset = 4;
// FvwmPager's MoveThreshold: a middle press that moves less is a click.
constexpr int dragThreshold = 3;

// The font at the whole size in the screen's pixels that xftName() asks fvwm for, so that both
// measure alike: FvwmPager lays out its labels in the screen's pixels.
QFont inDevicePixels(const QFont& font, qreal ratio)
{
    QFont sized = font;
    sized.setPixelSize(qRound(QFontInfo(font).pixelSize() * ratio));
    return sized;
}

int deskCount(const WorldViewSettings& settings) { return settings.currentDesk ? 1 : 2; }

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

// FvwmMFL hands fvwm FVWMMFL_SOCKET only after StartFunction has run, so a panel started there
// never has it. FvwmCommand finds the socket without it.
bool fvwmReachable()
{
    return qEnvironmentVariableIsSet("FVWM_IS_FVWM3")
        && !QStandardPaths::findExecutable(u"FvwmCommand"_s).isEmpty();
}

QSize pagerSize(int width, QSize screen, int labelHeight, const WorldViewSettings& settings)
{
    const int page = settings.deskHeight ? qRound(double(width) * *settings.deskHeight / 100.0)
                                         : qRound(double(width) * screen.height() / screen.width());
    return QSize(width, deskCount(settings) * (labelHeight + page));
}

QRect pagerArea(QSize widget)
{
    return QRect(QPoint(), widget)
        .adjusted(wellMargin + wellInset, wellInset, -wellMargin - wellInset, -wellInset);
}

QString xftName(const QFont& font)
{
    // fontconfig's names for the weights 100 to 900.
    static constexpr std::array weights { "thin"_L1, "extralight"_L1, "light"_L1, "regular"_L1,
        "medium"_L1, "semibold"_L1, "bold"_L1, "extrabold"_L1, "black"_L1 };
    const QFontInfo info(font);
    const std::size_t weight = std::clamp((info.weight() + 50) / 100, 1, 9) - 1;
    return u"xft:%1:pixelsize=%2:weight=%3%4"_s.arg(info.family(),
        QString::number(info.pixelSize()), weights[weight],
        info.italic() ? u":slant=italic"_s : QString());
}

QStringList pagerColorsets(const Palette& palette)
{
    const auto colorset = [](int number, const QColor& fore, const QColor& back) {
        return u"Colorset %1 fg %2, bg %3, Plain, NoShape"_s.arg(
            QString::number(number), fore.name(), back.name());
    };
    return { colorset(deskColorset, palette.tone(-4), palette.tone(-2)),
        colorset(hilightColorset, palette.ink, palette.tone(0)),
        colorset(windowColorset, palette.tone(-6), palette.tone(-1)),
        colorset(focusColorset, palette.tone(-6), palette.tone(2)) };
}

QStringList pagerLaunch(
    const Palette& palette, const QString& font, QSize size, const WorldViewSettings& settings)
{
    QStringList commands { u"KillModule FvwmPager "_s + alias,
        u"DestroyModuleConfig "_s + alias + u":*"_s };
    for (const QString& option :
        { u"Colorset %1"_s.arg(deskColorset), u"HilightColorset %1"_s.arg(hilightColorset),
            u"WindowColorset %1"_s.arg(windowColorset), u"FocusColorset %1"_s.arg(focusColorset),
            u"Font "_s + font, u"Rows %1"_s.arg(deskCount(settings)), u"SolidSeparators"_s,
            u"HideSmallWindows"_s, u"UseSkipList"_s,
            u"Geometry %1x%2"_s.arg(size.width()).arg(size.height()) })
        commands.append(u"*"_s + alias + u": "_s + option);
    if (settings.icons)
        commands.append(u"*"_s + alias + u": MiniIcons"_s);
    commands.append(pagerColorsets(palette));
    // FvwmPager takes * for the first desk to mean whichever desk is current.
    commands.append(u"Module FvwmPager "_s + alias + (settings.currentDesk ? u" *"_s : u" 0 1"_s));
    return commands;
}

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
    if (!windows)
        return;
    m_world = windows->world();
    connect(windows, &WindowModel::worldChanged, this, [this] { setWorld(m_windows->world()); });
    connect(windows, &WindowModel::changed, this, [this] {
        loadIcons(true);
        update();
    });
    m_settle.setSingleShot(true);
    m_settle.setInterval(settleMs);
    connect(&m_settle, &QTimer::timeout, this, &WorldView::launch);
    m_deadline.setSingleShot(true);
    m_deadline.setInterval(deadlineMs);
    connect(&m_deadline, &QTimer::timeout, this, [this] { failed("FvwmPager showed no window"); });

    m_fvwm.setProgram(u"FvwmCommand"_s);
    m_fvwm.setArguments({ u"-c"_s });
    m_fvwm.setProcessChannelMode(QProcess::MergedChannels);
    connect(&m_fvwm, &QProcess::finished, this, [this](int code, QProcess::ExitStatus status) {
        const QByteArray output = "FvwmCommand failed: " + m_fvwm.readAll().trimmed();
        if (status != QProcess::NormalExit || code != 0) {
            if (m_launching)
                failed(output);
            else
                qWarning("worldview: %s", output.constData());
        }
        flush();
    });
    loadIcons(true);
    if (m_settings.pager)
        startPager();
}

WorldView::~WorldView() { stopPager(); }

QString WorldView::id() const { return u"worldview"_s; }

int WorldView::heightForWidth(int width) const
{
    if (!m_settings.pager)
        return worldLayout(width, m_world.grid, m_world.page).height;
    const qreal ratio = devicePixelRatio();
    const int label
        = qCeil((QFontMetrics(inDevicePixels(font(), ratio)).height() + labelPadding) / ratio);
    const int inside = width - 2 * (wellMargin + wellInset);
    return pagerSize(inside, m_screen, label, m_settings).height() + 2 * wellInset;
}

QWidget* WorldView::settingsPage()
{
    auto* page = new Body;
    auto* pager = new QCheckBox(u"Pager"_s, page);
    pager->setChecked(m_settings.pager);
    auto* desks = new QComboBox(page);
    desks->addItems({ u"All"_s, u"Current"_s });
    desks->setCurrentIndex(m_settings.currentDesk ? 1 : 0);
    auto* height = new QSpinBox(page);
    height->setRange(0, 400);
    height->setSingleStep(5);
    height->setSuffix(u" %"_s);
    height->setSpecialValueText(u"Screen"_s);
    height->setToolTip(u"Percent of the desk's width"_s);
    height->setValue(m_settings.deskHeight.value_or(0));
    auto* icons = new QCheckBox(u"Icons"_s, page);
    icons->setChecked(m_settings.icons);
    auto* frames = new QWidget(page);
    auto* column = new QVBoxLayout(frames);
    column->setContentsMargins(0, 0, 0, 0);
    column->addWidget(new QLabel(u"Window frames:"_s, frames));
    auto* group = new QButtonGroup(frames);
    const std::array<std::pair<QString, WorldFrames>, 3> modes {
        { { u"Always"_s, WorldFrames::Always }, { u"Never"_s, WorldFrames::Never },
            { u"By size"_s, WorldFrames::BySize } }
    };
    for (const auto& [text, mode] : modes) {
        auto* radio = new QRadioButton(text, frames);
        radio->setChecked(mode == m_settings.frames);
        group->addButton(radio, int(mode));
        column->addWidget(radio);
    }
    Rows* rows = page->rows();
    rows->add(pager);
    rows->add(icons);
    rows->add(u"Desks:"_s, desks);
    rows->add(u"Desk height:"_s, height);
    rows->addRow(frames);
    const auto showPagerRows = [rows, desks, height, frames](bool shown) {
        rows->setRowVisible(desks, shown);
        rows->setRowVisible(height, shown);
        rows->setRowVisible(frames, !shown);
    };
    showPagerRows(m_settings.pager);
    connect(pager, &QCheckBox::toggled, this, [this, showPagerRows](bool checked) {
        WorldViewSettings settings = m_settings;
        settings.pager = checked;
        setSettings(settings);
        showPagerRows(checked);
    });
    connect(icons, &QCheckBox::toggled, this, [this](bool checked) {
        WorldViewSettings settings = m_settings;
        settings.icons = checked;
        setSettings(settings);
    });
    connect(group, &QButtonGroup::idClicked, this, [this](int mode) {
        WorldViewSettings settings = m_settings;
        settings.frames = WorldFrames(mode);
        setSettings(settings);
    });
    connect(desks, &QComboBox::currentIndexChanged, this, [this](int index) {
        WorldViewSettings settings = m_settings;
        settings.currentDesk = index == 1;
        setSettings(settings);
    });
    connect(height, &QSpinBox::valueChanged, this, [this](int value) {
        WorldViewSettings settings = m_settings;
        settings.deskHeight = value > 0 ? std::optional(value) : std::nullopt;
        setSettings(settings);
    });
    return page;
}

// Settings that leave the slot's size as it was still need a new pager.
void WorldView::setSettings(const WorldViewSettings& settings)
{
    const bool pagerChanged = settings.pager != m_settings.pager;
    const bool iconsChanged = pagerChanged || settings.icons != m_settings.icons;
    m_settings = settings;
    if (iconsChanged)
        loadIcons(true);
    emit heightChanged();
    update();
    writeSettings(*m_store, settings);
    if (!m_windows)
        return;
    if (pagerChanged) {
        if (settings.pager)
            startPager();
        else
            stopPager();
    } else if (m_slot) {
        m_launched = QSize();
        m_settle.start();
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
        emit heightChanged();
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
    emit heightChanged();
}

void WorldView::paletteSettled()
{
    if (m_slot)
        send(pagerColorsets(m_palette));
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
    paint::trough(p, rect().adjusted(wellMargin, 0, -wellMargin, 0), m_palette);
}

void WorldView::resizeEvent(QResizeEvent*)
{
    if (!m_slot)
        return;
    m_slot->setGeometry(pagerArea(size()));
    m_settle.start();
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
            send({ u"GotoPage %1 %2"_s.arg(page->x()).arg(page->y()) });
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
        send({ window + u"FlipFocus NoWarp"_s });
        return;
    }
    update();
    const WorldLayout layout = worldLayout(width(), m_world.grid, m_world.page);
    const QPoint at = event->position().toPoint();
    if (!layout.grid.contains(at))
        return;
    const QPoint by = worldPoint(layout, at) - worldPoint(layout, grab.pressed);
    send({ window + QString::asprintf("Move w%+dp w%+dp", by.x(), by.y()), window + u"Raise"_s });
}

// The press gave jian the pointer, as an implicit grab, and fvwm's interactive move needs it. So
// FvwmPager calls XUngrabPointer before its Move Pointer.
void WorldView::handOff()
{
    xcb_connection_t* connection = m_windows->connection().xcb();
    xcb_ungrab_pointer(connection, XCB_CURRENT_TIME);
    xcb_flush(connection);
    const QString window = u"WindowId 0x%1 "_s.arg(m_grab->window, 0, 16);
    send({ window + u"Raise"_s, window + u"Move Pointer"_s });
    m_grab.reset();
    update();
}

void WorldView::startPager()
{
    m_slot = new ForeignSlot(*m_windows, this);
    m_slot->setGeometry(pagerArea(size()));
    m_slot->show();
    connect(m_slot, &ForeignSlot::embedded, this, [this] {
        m_deadline.stop();
        m_launching = false;
        m_retries = 0;
        m_settle.start();
    });
    // Losing the pager otherwise than to its successor means fvwm restarted or the module died.
    connect(m_slot, &ForeignSlot::lost, this, [this] {
        if (!m_launching)
            relaunchSoon();
    });
    m_settle.start();
}

void WorldView::stopPager()
{
    if (!m_slot)
        return;
    m_settle.stop();
    m_deadline.stop();
    m_launching = false;
    m_retries = 0;
    m_launched = QSize();
    delete std::exchange(m_slot, nullptr);
    QProcess::startDetached(u"FvwmCommand"_s, { u"KillModule FvwmPager "_s + alias });
}

// One launch at a time, or the window of the first could be taken and then killed by the second.
// A size that changes meanwhile is picked up when the window arrives.
void WorldView::launch()
{
    if (!m_slot)
        return;
    const QSize size = m_slot->size();
    if (m_launching || size == m_launched || size.isEmpty())
        return;
    m_launched = size;
    m_launching = true;
    m_deadline.start();
    m_slot->find(alias);
    const qreal ratio = devicePixelRatio();
    send(pagerLaunch(m_palette, xftName(inDevicePixels(font(), ratio)), size * ratio, m_settings));
}

// A launch comes to nothing while fvwm restarts, which is also when it kills the pager.
void WorldView::failed(const QByteArray& why)
{
    m_deadline.stop();
    m_launching = false;
    if (m_retries == retries) {
        qWarning("worldview: %s", why.constData());
        return;
    }
    ++m_retries;
    relaunchSoon();
}

void WorldView::relaunchSoon()
{
    m_launched = QSize();
    QTimer::singleShot(retryMs, this, &WorldView::launch);
}

void WorldView::send(const QStringList& commands)
{
    m_queued.append(commands);
    if (m_fvwm.state() == QProcess::NotRunning)
        flush();
}

// One FvwmCommand at a time, so that fvwm takes the commands in the order they were sent.
void WorldView::flush()
{
    if (m_queued.isEmpty())
        return;
    m_fvwm.start();
    m_fvwm.write((m_queued.join(u'\n') + u'\n').toUtf8());
    m_fvwm.closeWriteChannel();
    m_queued.clear();
}
