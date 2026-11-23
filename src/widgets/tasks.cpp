#include "widgets/tasks.h"
#include "paint/bevel.h"
#include "paint/font.h"
#include "palette/oklab.h"
#include "palette/palette.h"
#include "x11/requests.h"
#include "x11/thumbnails.h"
#include "x11/trace.h"
#include "x11/windowmodel.h"

#include <QCheckBox>
#include <QContextMenuEvent>
#include <QFormLayout>
#include <QHelpEvent>
#include <QMenu>
#include <QPainter>
#include <QSpinBox>
#include <QTextDocument>
#include <QToolTip>

#include <algorithm>
#include <utility>

using namespace Qt::StringLiterals;

namespace {

constexpr int rowIcon = 16;
// Of a row: the icon's left edge, and the gaps either side of the title.
constexpr int iconLeft = 6;
constexpr int titleLeft = 6;
constexpr int titleRight = 4;
// How many tones a slat's lit and shaded edges lie from its face.
constexpr int slatShade = 3;
// How far a minimized window's title lies from the ink toward its face.
constexpr double minimizedFade = 0.5;

int faceTone(const Client& client, bool hovered)
{
    return client.focused || hovered ? 2 : client.minimized ? -1 : 0;
}

// Raised a little from the face, lit along the top and shaded along the bottom, the other way
// round when pressed in. Given the side the light comes from, its sides are shaded too.
void slat(QPainter& p, const QRect& r, const Palette& palette, int face, bool pressed,
    std::optional<Qt::Edge> light)
{
    const auto shifted = [&](int delta) {
        return palette.tone(std::clamp(face + delta, darkestTone, lightestTone));
    };
    QColor lit = shifted(slatShade);
    QColor shaded = shifted(-slatShade);
    if (pressed)
        std::swap(lit, shaded);
    const int near = light == Qt::LeftEdge ? r.left() : r.right();
    const int far = light == Qt::LeftEdge ? r.right() : r.left();
    p.fillRect(r, palette.tone(face));
    p.setPen(lit);
    p.drawLine(r.topLeft(), r.topRight());
    if (light)
        p.drawLine(near, r.top(), near, r.bottom());
    p.setPen(shaded);
    p.drawLine(r.bottomLeft(), r.bottomRight());
    if (light)
        p.drawLine(far, r.top(), far, r.bottom());
}

QFont titleFont(const QFont& base, const Client& client)
{
    return client.focused ? paint::semibold(base) : base;
}

QString titleOf(const Client& client)
{
    return client.title.isEmpty() ? u"(untitled)"_s : client.title;
}

// Elided to the box's width and centred in its height.
void drawTitle(QPainter& p, const QRect& box, const Client& client, const QFont& base,
    const Palette& palette, int face)
{
    const QFont font = titleFont(base, client);
    const QFontMetrics metrics(font);
    p.setPen(client.minimized ? mix(palette.ink, palette.tone(face), minimizedFade) : palette.ink);
    p.setFont(font);
    p.drawText(box.left(), box.top() + (box.height() + metrics.capHeight()) / 2,
        metrics.elidedText(titleOf(client), Qt::ElideRight, box.width()));
}

bool showsTitle(const QRect& tile) { return tile.width() >= 2 * tile.height(); }

void drawIcon(QPainter& p, const QImage& icon, const QRect& box)
{
    p.drawImage(
        box.topLeft(), icon.scaled(box.size(), Qt::KeepAspectRatio, Qt::SmoothTransformation));
}

// Scaled to cover `box`'s width and `height` pixels, top first, so that a box shorter than
// `height` crops the capture rather than squashing it.
void drawCropped(QPainter& p, const QImage& image, const QRect& box, int height)
{
    const double scale
        = std::max(double(box.width()) / image.width(), double(height) / image.height());
    const QImage scaled = image.scaled(qRound(image.width() * scale),
        qRound(image.height() * scale), Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    p.save();
    p.setClipRect(box, Qt::IntersectClip);
    p.drawImage(box.left() + (box.width() - scaled.width()) / 2, box.top(), scaled);
    p.restore();
}

} // namespace

Tasks::Tasks(
    const Palette& palette, const TaskSettings& settings, WindowModel* model, QWidget* parent)
    : ShelfWidget(parent)
    , m_palette(palette)
    , m_settings(settings)
    , m_model(model)
{
    setMouseTracking(true);
    if (m_model) {
        connect(m_model, &WindowModel::changed, this, [this] { setClients(m_model->shown()); });
        setClients(m_model->shown());
    }
}

QString Tasks::id() const { return u"tasks"_s; }

int Tasks::heightForWidth(int width) const { return naturalHeight(width, m_counts, m_settings); }

QWidget* Tasks::settingsPage()
{
    auto* page = new QWidget;
    const auto spinBox = [page](int value, int least, int most) {
        auto* box = new QSpinBox(page);
        box->setRange(least, most);
        box->setValue(value);
        box->setSuffix(u" px"_s);
        return box;
    };
    auto* tile = spinBox(m_settings.tile, smallestTile, largestTile);
    auto* thumbnail = spinBox(m_settings.thumbnailHeight, rowHeight, largestCapture);
    auto* floor = spinBox(m_settings.thumbnailFloor, rowHeight, largestCapture);
    auto* pinned = new QCheckBox(u"Pinned at bottom"_s, page);
    pinned->setChecked(m_settings.pinnedAtBottom);
    auto* minimized = new QCheckBox(u"Minimized at bottom"_s, page);
    minimized->setChecked(m_settings.minimizedAtBottom);
    auto* form = new QFormLayout(page);
    form->setFieldGrowthPolicy(QFormLayout::FieldsStayAtSizeHint);
    form->addRow(u"Tile size"_s, tile);
    form->addRow(u"Thumbnail height"_s, thumbnail);
    form->addRow(u"Smallest thumbnail"_s, floor);
    form->addRow(QString(), pinned);
    form->addRow(QString(), minimized);
    const auto chosen = [this, tile, thumbnail, floor, pinned, minimized] {
        setSettings({ tile->value(), thumbnail->value(), floor->value(), pinned->isChecked(),
            minimized->isChecked() });
    };
    for (QSpinBox* box : { tile, thumbnail, floor })
        connect(box, &QSpinBox::valueChanged, this, chosen);
    for (QCheckBox* box : { pinned, minimized })
        connect(box, &QCheckBox::toggled, this, chosen);
    return page;
}

void Tasks::setSettings(const TaskSettings& settings)
{
    m_settings = settings;
    emit heightChanged();
    update();
    emit settingsChosen(settings);
}

int Tasks::minimumHeightForWidth(int width) const
{
    return ::minimumHeight(width, m_counts, m_settings);
}

void Tasks::setClients(const std::vector<Client>& clients)
{
    const TaskCounts before = m_counts;
    m_tasks = taskOrder(clients);
    m_counts = countTasks(m_tasks);
    if (m_counts.pinned != before.pinned || m_counts.rows != before.rows
        || m_counts.thumbnails != before.thumbnails)
        emit heightChanged();
    update();
}

bool Tasks::event(QEvent* event)
{
    if (event->type() != QEvent::ToolTip)
        return ShelfWidget::event(event);
    const auto* help = static_cast<QHelpEvent*>(event);
    const Layout l = layout();
    const std::optional<std::size_t> task = taskAt(l, help->pos());
    if (task && m_tasks[*task].pinned && !showsTitle(l.rects[*task])) {
        // A tooltip renders anything that looks like markup, and any program can set a title.
        QToolTip::showText(
            help->globalPos(), Qt::convertFromPlainText(titleOf(m_tasks[*task])), this);
    } else {
        QToolTip::hideText();
        event->ignore();
    }
    return true;
}

void Tasks::paintEvent(QPaintEvent*)
{
    const Layout l = layout();
    const std::optional<std::size_t> hovered = m_mouse ? taskAt(l, *m_mouse) : std::nullopt;
    QPainter p(this);
    p.fillRect(rect(), m_palette.tone(0));
    for (std::size_t i = 0; i < m_tasks.size(); ++i) {
        const bool tile = m_tasks[i].pinned;
        p.setClipRect(tile ? l.tiles : l.rows);
        if (tile)
            paintTile(p, l, i, i == hovered);
        else
            paintRow(p, l, i, i == hovered);
    }
    qCInfo(traceX, "%.3f tasks painted %zu", traceClock(), m_tasks.size());
}

void Tasks::mouseMoveEvent(QMouseEvent* event)
{
    const Layout l = layout();
    const std::optional<std::size_t> before = m_mouse ? taskAt(l, *m_mouse) : std::nullopt;
    m_mouse = event->position().toPoint();
    if (taskAt(l, *m_mouse) != before)
        update();
}

void Tasks::leaveEvent(QEvent*)
{
    m_mouse.reset();
    update();
}

void Tasks::mouseReleaseEvent(QMouseEvent* event)
{
    const std::optional<std::size_t> task = taskAt(layout(), event->position().toPoint());
    if (!m_model || !task)
        return;
    if (event->button() == Qt::LeftButton)
        m_model->toggle(m_tasks[*task].window);
    else if (event->button() == Qt::MiddleButton)
        closeClient(m_model->connection(), m_tasks[*task].window);
}

// Away from a task the event goes on to the panel and its own menu.
void Tasks::contextMenuEvent(QContextMenuEvent* event)
{
    const std::optional<std::size_t> task = taskAt(layout(), event->pos());
    if (!m_model || !task) {
        event->ignore();
        return;
    }
    const Client& client = m_tasks[*task];
    const quint32 window = client.window;
    const XConnection* x = &m_model->connection();
    auto* menu = new QMenu(this);
    menu->setAttribute(Qt::WA_DeleteOnClose);
    menu->addAction(client.pinned ? u"Unpin"_s : u"Pin"_s, this,
        [x, window, pin = !client.pinned] { setClientPinned(*x, window, pin); });
    menu->addSeparator();
    if (client.minimized)
        menu->addAction(u"Restore"_s, this, [x, window] { activateClient(*x, window); });
    else
        menu->addAction(u"Minimize"_s, this, [x, window] { minimizeClient(*x, window); });
    menu->addAction(client.maximized ? u"Unmaximize"_s : u"Maximize"_s, this,
        [x, window, maximize = !client.maximized] { setClientMaximized(*x, window, maximize); });
    menu->addSeparator();
    menu->addAction(u"Close"_s, this, [x, window] { closeClient(*x, window); });
    menu->popup(event->globalPos());
}

void Tasks::wheelEvent(QWheelEvent* event)
{
    const int range = layout().scrollRange;
    if (range == 0) {
        event->ignore();
        return;
    }
    const int scroll = std::clamp(m_scroll, 0, range) - event->angleDelta().y() * rowHeight / 120;
    m_scroll = std::clamp(scroll, 0, range);
    update();
}

// Pinned tasks come first in m_tasks, so a task's index is also its place in the grid.
Tasks::Layout Tasks::layout() const
{
    const TaskFit fit = fitTasks(size(), m_counts, m_settings);
    const TaskAreas areas = taskAreas(size(), m_counts, m_settings);
    const std::vector<QRect> tiles = tileRects(m_counts.pinned, width(), m_settings.tile);
    Layout l;
    l.tiles = areas.tiles;
    l.rows = areas.rows;
    l.scrollRange = std::max(0, fit.listHeight - l.rows.height());
    int slack = m_settings.minimizedAtBottom ? std::max(0, l.rows.height() - fit.listHeight) : 0;
    const std::vector<quint32> kept = keptThumbnails(m_tasks, fit.thumbnails);
    int y = l.rows.top() - std::clamp(m_scroll, 0, l.scrollRange);
    for (std::size_t i = 0; i < m_tasks.size(); ++i) {
        if (m_tasks[i].pinned) {
            l.rects.push_back(tiles[i].translated(l.tiles.topLeft()));
            l.thumbnails.push_back(0);
            continue;
        }
        if (m_tasks[i].minimized)
            y += std::exchange(slack, 0);
        const bool shows = std::ranges::find(kept, m_tasks[i].window) != kept.end();
        const int thumbnail = shows ? fit.thumbnailHeight : 0;
        const int height = rowHeight + (shows ? thumbnailPadding + thumbnail : 0);
        l.rects.emplace_back(0, y, width(), height);
        l.thumbnails.push_back(thumbnail);
        y += height;
    }
    return l;
}

std::optional<std::size_t> Tasks::taskAt(const Layout& layout, QPoint pos) const
{
    for (std::size_t i = 0; i < m_tasks.size(); ++i)
        if (layout.rects[i].contains(pos)
            && (m_tasks[i].pinned ? layout.tiles : layout.rows).contains(pos))
            return i;
    return std::nullopt;
}

void Tasks::paintTile(QPainter& p, const Layout& layout, std::size_t task, bool hovered) const
{
    const Client& client = m_tasks[task];
    const QRect r = layout.rects[task];
    const int face = faceTone(client, hovered);
    slat(p, r, m_palette, face, client.focused, light());

    // Three quarters of the tile's height, as Photon's 24 in 32.
    const int size = r.height() * 3 / 4;
    const int inset = (r.height() - size) / 2;
    const bool titled = showsTitle(r);
    const QRect icon(
        r.left() + (titled ? inset : (r.width() - size) / 2), r.top() + inset, size, size);
    if (!client.icon.isNull()) {
        p.setOpacity(client.minimized ? 0.6 : 1);
        drawIcon(p, client.icon, icon);
        p.setOpacity(1);
    } else {
        p.setPen(m_palette.ink);
        p.setFont(titleFont(font(), client));
        p.drawText(icon, Qt::AlignCenter, client.title.isEmpty() ? u"?"_s : client.title.left(1));
    }
    if (titled) {
        const int x = icon.right() + 1 + inset;
        drawTitle(p, QRect(x, r.top(), r.right() - x - inset, r.height()), client, font(),
            m_palette, face);
    }
}

void Tasks::paintRow(QPainter& p, const Layout& layout, std::size_t task, bool hovered) const
{
    const Client& client = m_tasks[task];
    const QRect r = layout.rects[task];
    const int face = faceTone(client, hovered);
    slat(p, r, m_palette, face, client.focused, std::nullopt);

    const QRect icon(r.left() + iconLeft, r.top() + (rowHeight - rowIcon) / 2, rowIcon, rowIcon);
    if (!client.icon.isNull())
        drawIcon(p, client.icon, icon);
    const int x = icon.right() + 1 + titleLeft;
    drawTitle(p, QRect(x, r.top(), r.right() - x - titleRight, rowHeight), client, font(),
        m_palette, face);

    if (const int thumbnail = layout.thumbnails[task]; thumbnail > 0) {
        const QRect trough(r.left() + troughMargin, r.top() + rowHeight + troughTop,
            r.width() - 2 * troughMargin, thumbnail + 2 * troughInset);
        paint::trough(p, trough, m_palette, light());
        drawCropped(p, client.thumbnail,
            trough.adjusted(troughInset, troughInset, -troughInset, -troughInset),
            m_settings.thumbnailHeight);
    }
}
