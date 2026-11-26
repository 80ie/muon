#include "widgets/tray.h"
#include "palette/palette.h"
#include "widgets/foreignslot.h"
#include "x11/connection.h"
#include "x11/reply.h"
#include "x11/windowmodel.h"

#include <QLoggingCategory>
#include <QPainter>
#include <QProcess>

#include <algorithm>
#include <utility>
#include <vector>

using namespace Qt::StringLiterals;

namespace {

Q_LOGGING_CATEGORY(trayLog, "jian.tray", QtInfoMsg)

constexpr int iconSize = 22;
constexpr int slotSize = 26;
constexpr int inset = 6;

QString geometryOf(const QStringList& arguments)
{
    const qsizetype at = arguments.indexOf(u"--geometry"_s);
    return at < 0 ? QString() : arguments.value(at + 1);
}

} // namespace

QStringList trayArguments(int columns, qreal ratio)
{
    return { u"--config"_s, u"/dev/null"_s, u"--parent-bg"_s, u"--geometry"_s,
        u"%1x1"_s.arg(columns), u"--max-geometry"_s, u"%1x0"_s.arg(columns), u"--icon-size"_s,
        QString::number(qRound(iconSize * ratio)), u"--slot-size"_s,
        QString::number(qRound(slotSize * ratio)), u"--kludges"_s, u"force_icons_size"_s,
        u"--skip-taskbar"_s };
}

int trayColumns(int width) { return std::max(1, (width - 2 * inset) / slotSize); }

int trayHeight(int width, int icons)
{
    const int columns = trayColumns(width);
    return std::max(1, (icons + columns - 1) / columns) * slotSize;
}

int countIcons(std::span<const QRect> geometries)
{
    return int(std::ranges::count_if(geometries, [](const QRect& r) {
        return r.x() >= 0 && r.y() >= 0 && r.width() > 1 && r.height() > 1;
    }));
}

Tray::Tray(const Palette& palette, WindowModel* windows, QWidget* parent)
    : ShelfWidget(parent)
    , m_palette(palette)
    , m_windows(windows)
{
    if (!m_windows)
        return;
    m_slot = new ForeignSlot(*m_windows, this);
    m_measure.setSingleShot(true);
    connect(&m_measure, &QTimer::timeout, this, &Tray::measure);
    // A new widget is resized to Qt's 100 px before the panel lays it out, so the columns are
    // decided once the event loop is back, and only for a widget that is shown.
    m_reconcile.setSingleShot(true);
    connect(&m_reconcile, &QTimer::timeout, this, [this] {
        if (isVisible())
            reconcile();
    });
    connect(m_slot, &ForeignSlot::embedded, this, [this] {
        qCInfo(trayLog, "embedded tray 0x%x", m_slot->window());
        mark();
        m_measure.start();
        m_reconcile.start();
    });
    connect(m_slot, &ForeignSlot::reparented, this, &Tray::recolor);
    connect(m_slot, &ForeignSlot::configured, &m_measure, qOverload<>(&QTimer::start));
    connect(m_slot, &ForeignSlot::lost, this, [this](quint32 window) {
        const bool stopped = std::exchange(m_stopping, false);
        if (stopped)
            qCInfo(trayLog, "tray 0x%x exited, as asked", window);
        else
            qCWarning(trayLog, "tray 0x%x exited, not asked", window);
        m_arguments.clear();
        setIcons(0);
        if (stopped)
            m_reconcile.start();
    });
}

Tray::~Tray()
{
    if (m_slot && m_slot->window())
        stop();
}

QString Tray::id() const { return u"tray"_s; }

int Tray::heightForWidth(int width) const { return trayHeight(width, m_icons); }

void Tray::paletteSettled() { recolor(); }

void Tray::paintEvent(QPaintEvent*) { QPainter(this).fillRect(rect(), m_palette.tone(0)); }

void Tray::resizeEvent(QResizeEvent*)
{
    if (!m_slot)
        return;
    m_slot->setGeometry(inset, 0, trayColumns(width()) * slotSize, height());
    m_reconcile.start();
}

void Tray::showEvent(QShowEvent*)
{
    if (m_slot)
        m_reconcile.start();
}

// Takes back a stalonetray an earlier panel launched, which its mark tells from anyone else's.
void Tray::adopt()
{
    xcb_connection_t* c = m_windows->connection().xcb();
    const xcb_atom_t atom = m_windows->connection().atoms().trayArguments;
    std::vector<std::pair<quint32, xcb_get_property_cookie_t>> cookies;
    for (const Client& client : m_windows->clients())
        if (client.instance == u"stalonetray")
            cookies.emplace_back(client.window,
                xcb_get_property(c, false, client.window, atom, XCB_ATOM_ANY, 0, 1024));
    for (const auto& [window, cookie] : cookies) {
        const auto reply = take(c, xcb_get_property_reply, cookie);
        const QByteArrayView value = bytes(reply);
        if (value.isEmpty() || !m_arguments.isEmpty())
            continue;
        m_arguments = QString::fromUtf8(value).split(u'\n');
        qCInfo(trayLog, "took back tray 0x%x, geometry %s", window,
            qUtf8Printable(geometryOf(m_arguments)));
        m_slot->embed(window);
    }
}

// Brings the tray to the arguments the width calls for, by way of a new stalonetray if need be.
// The old one has to let go of the selection before the new one starts.
void Tray::reconcile()
{
    if (!m_slot)
        return;
    if (m_arguments.isEmpty())
        adopt();
    const QStringList wanted = trayArguments(trayColumns(width()), devicePixelRatio());
    if (wanted == m_arguments)
        return;
    if (m_arguments.isEmpty())
        start(wanted);
    else if (m_slot->window() && !m_stopping)
        stop();
}

// In a session of its own, so that it lives on when the panel dies.
void Tray::start(const QStringList& arguments)
{
    qint64 pid = 0;
    if (!QProcess::startDetached(u"stalonetray"_s, arguments, QString(), &pid)) {
        qCWarning(trayLog, "cannot start stalonetray");
        return;
    }
    qCInfo(trayLog, "started stalonetray, pid %lld, geometry %s", pid,
        qUtf8Printable(geometryOf(arguments)));
    m_arguments = arguments;
    m_slot->find(u"stalonetray"_s);
}

// As a window manager closes it, which stalonetray answers by handing its icons back first.
// Killed outright, it takes some programs' icons down with it.
void Tray::stop()
{
    qCInfo(trayLog, "asking tray 0x%x to close", m_slot->window());
    m_stopping = true;
    const XConnection& x = m_windows->connection();
    xcb_client_message_event_t message { };
    message.response_type = XCB_CLIENT_MESSAGE;
    message.format = 32;
    message.window = m_slot->window();
    message.type = x.atoms().wmProtocols;
    message.data.data32[0] = x.atoms().wmDeleteWindow;
    message.data.data32[1] = XCB_CURRENT_TIME;
    discard(x.xcb(),
        xcb_send_event_checked(x.xcb(), false, message.window, XCB_EVENT_MASK_NO_EVENT,
            reinterpret_cast<const char*>(&message)));
    xcb_flush(x.xcb());
}

// stalonetray takes its background from its parent, as do its icons, so the new color is the
// parent's background pixel and a redraw of stalonetray's window.
void Tray::recolor()
{
    const quint32 parent = m_slot ? m_slot->parentWindow() : 0;
    if (!parent)
        return;
    xcb_connection_t* c = m_windows->connection().xcb();
    const quint32 pixel = m_palette.tone(0).rgb() & 0xffffff;
    discard(c, xcb_change_window_attributes_checked(c, parent, XCB_CW_BACK_PIXEL, &pixel));
    discard(c, xcb_clear_area_checked(c, true, m_slot->window(), 0, 0, 0, 0));
    xcb_flush(c);
}

void Tray::mark()
{
    const XConnection& x = m_windows->connection();
    const QByteArray value = m_arguments.join(u'\n').toUtf8();
    discard(x.xcb(),
        xcb_change_property_checked(x.xcb(), XCB_PROP_MODE_REPLACE, m_slot->window(),
            x.atoms().trayArguments, x.atoms().utf8String, 8, value.size(), value.constData()));
    xcb_flush(x.xcb());
}

// stalonetray resizes its window when it gains or loses a row, which is when this runs.
void Tray::measure()
{
    if (!m_slot->window())
        return;
    xcb_connection_t* c = m_windows->connection().xcb();
    const auto tree = take(c, xcb_query_tree_reply, xcb_query_tree(c, m_slot->window()));
    if (!tree)
        return;
    const std::span<const xcb_window_t> children(
        xcb_query_tree_children(tree.get()), xcb_query_tree_children_length(tree.get()));
    std::vector<xcb_get_geometry_cookie_t> cookies;
    for (xcb_window_t child : children)
        cookies.push_back(xcb_get_geometry(c, child));
    std::vector<QRect> geometries;
    for (xcb_get_geometry_cookie_t cookie : cookies)
        if (const auto geometry = take(c, xcb_get_geometry_reply, cookie))
            geometries.emplace_back(geometry->x, geometry->y, geometry->width, geometry->height);
    setIcons(countIcons(geometries));
}

void Tray::setIcons(int icons)
{
    const int before = heightForWidth(width());
    m_icons = icons;
    if (heightForWidth(width()) != before)
        emit heightChanged();
}
