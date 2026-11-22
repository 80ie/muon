#include "widgets/tasks.h"
#include "paint/bevel.h"
#include "paint/font.h"
#include "palette/palette.h"
#include "x11/requests.h"
#include "x11/trace.h"
#include "x11/windowmodel.h"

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
// Around a capture: the trough's margin in its row, and the capture's in the trough.
constexpr int troughMargin = 6;
constexpr int troughTop = 4;
constexpr int troughInset = 4;
// How many tones a slat's lit and shaded edges lie from its face.
constexpr int slatShade = 3;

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

void drawIcon(QPainter& p, const QImage& icon, const QRect& box)
{
    p.drawImage(
        box.topLeft(), icon.scaled(box.size(), Qt::KeepAspectRatio, Qt::SmoothTransformation));
}

// Filling `box`'s width at a fixed scale, top first, so that a shrinking box crops the capture
// rather than rescaling it.
void drawCropped(QPainter& p, const QImage& image, const QRect& box)
{
    const double scale
        = std::max(double(box.width()) / image.width(), double(largestThumbnail) / image.height());
    const QImage scaled = image.scaled(qRound(image.width() * scale),
        qRound(image.height() * scale), Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    p.save();
    p.setClipRect(box, Qt::IntersectClip);
    p.drawImage(box.left() + (box.width() - scaled.width()) / 2, box.top(), scaled);
    p.restore();
}

} // namespace

Tasks::Tasks(const Palette& palette, const TaskSizes& sizes, WindowModel* model, QWidget* parent)
    : ShelfWidget(parent)
    , m_palette(palette)
    , m_sizes(sizes)
    , m_model(model)
{
    setMouseTracking(true);
    if (m_model) {
        connect(m_model, &WindowModel::changed, this, [this] { setClients(m_model->shown()); });
        setClients(m_model->shown());
    }
}

QString Tasks::id() const { return u"tasks"_s; }

int Tasks::heightForWidth(int width) const { return naturalHeight(width, m_counts, m_sizes); }

QWidget* Tasks::settingsPage()
{
    auto* page = new QWidget;
    const auto spinBox = [page](int value, int least) {
        auto* box = new QSpinBox(page);
        box->setRange(least, largestThumbnail);
        box->setValue(value);
        box->setSuffix(u" px"_s);
        return box;
    };
    auto* tile = spinBox(m_sizes.tile, smallestTile);
    auto* floor = spinBox(m_sizes.thumbnailFloor, rowHeight);
    auto* form = new QFormLayout(page);
    form->setFieldGrowthPolicy(QFormLayout::FieldsStayAtSizeHint);
    form->addRow(u"Tile size"_s, tile);
    form->addRow(u"Smallest thumbnail"_s, floor);
    for (QSpinBox* box : { tile, floor })
        connect(box, &QSpinBox::valueChanged, this,
            [this, tile, floor] { setSizes({ tile->value(), floor->value() }); });
    return page;
}

void Tasks::setSizes(const TaskSizes& sizes)
{
    m_sizes = sizes;
    emit heightChanged();
    update();
    emit sizesChosen(sizes);
}

int Tasks::minimumHeightForWidth(int width) const
{
    return ::minimumHeight(width, m_counts, m_sizes);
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
    const std::optional<std::size_t> task = taskAt(layout(), help->pos());
    if (task && m_tasks[*task].pinned) {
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
    for (const QRect& section : { l.tiles, l.rows })
        p.fillRect(section, m_palette.tone(-1));
    if (!l.tiles.isNull() && !l.rows.isNull())
        paint::rule(p,
            QRect(0, l.tiles.bottom() + 1 + (sectionGap - paint::ruleHeight) / 2, width(),
                paint::ruleHeight),
            m_palette);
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
    const TaskFit fit = fitTasks(size(), m_counts, m_sizes);
    Layout l;
    int top = 0;
    const int tile = m_sizes.tile;
    const int columns = tileColumns(width(), tile);
    if (m_counts.pinned > 0) {
        const int gridRows = (m_counts.pinned + columns - 1) / columns;
        l.tiles = QRect(0, 0, width(), gridRows * tile - crack);
        top = l.tiles.bottom() + 1 + sectionGap;
    }
    if (m_counts.rows + m_counts.thumbnails > 0)
        l.rows = QRect(0, top, width(), height() - top);
    l.scrollRange = std::max(0, fit.listHeight - l.rows.height());
    const std::vector<quint32> kept = keptThumbnails(m_tasks, fit.thumbnails);
    int y = l.rows.top() - std::clamp(m_scroll, 0, l.scrollRange);
    for (std::size_t i = 0; i < m_tasks.size(); ++i) {
        if (m_tasks[i].pinned) {
            l.rects.emplace_back(int(i) % columns * tile, int(i) / columns * tile, tile, tile);
            l.thumbnails.push_back(0);
            continue;
        }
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
    const int columns = tileColumns(width(), m_sizes.tile);
    const QRect face = r.adjusted(0, 0, -crack, -crack);
    slat(p, face, m_palette, faceTone(client, hovered), client.focused, light());
    p.setPen(m_palette.tone(-4));
    p.drawLine(r.right(), r.top(), r.right(), face.bottom());
    const bool lastRow = int(task) / columns == (m_counts.pinned - 1) / columns;
    if (int(task) % columns == 0 && !lastRow)
        p.drawLine(0, r.bottom(), width() - 1, r.bottom());

    if (!client.icon.isNull()) {
        p.setOpacity(client.minimized ? 0.6 : 1);
        // Three quarters of the tile, as Photon's 24 in 32.
        const int icon = r.width() * 3 / 4;
        const int inset = (face.width() - icon) / 2;
        drawIcon(p, client.icon, QRect(face.left() + inset, face.top() + inset, icon, icon));
        p.setOpacity(1);
    } else {
        p.setPen(m_palette.ink);
        p.setFont(titleFont(font(), client));
        p.drawText(face, Qt::AlignCenter, client.title.isEmpty() ? u"?"_s : client.title.left(1));
    }
}

void Tasks::paintRow(QPainter& p, const Layout& layout, std::size_t task, bool hovered) const
{
    const Client& client = m_tasks[task];
    const QRect r = layout.rects[task];
    const bool last = task + 1 == m_tasks.size();
    slat(p, last ? r : r.adjusted(0, 0, 0, -crack), m_palette, faceTone(client, hovered),
        client.focused, std::nullopt);
    if (!last) {
        p.setPen(m_palette.tone(-4));
        p.drawLine(r.bottomLeft(), r.bottomRight());
    }

    const int line = rowHeight - crack;
    const QRect icon(r.left() + iconLeft, r.top() + (line - rowIcon) / 2, rowIcon, rowIcon);
    if (!client.icon.isNull())
        drawIcon(p, client.icon, icon);
    const QFont title = titleFont(font(), client);
    const QFontMetrics metrics(title);
    const int x = icon.right() + 1 + titleLeft;
    p.setPen(client.minimized ? m_palette.tone(-4) : m_palette.ink);
    p.setFont(title);
    p.drawText(x, r.top() + (line + metrics.capHeight()) / 2,
        metrics.elidedText(titleOf(client), Qt::ElideRight, r.right() - x - titleRight));

    if (const int thumbnail = layout.thumbnails[task]; thumbnail > 0) {
        const QRect trough(r.left() + troughMargin, r.top() + rowHeight + troughTop,
            r.width() - 2 * troughMargin, thumbnail + 2 * troughInset);
        paint::trough(p, trough, m_palette, light());
        drawCropped(p, client.thumbnail,
            trough.adjusted(troughInset, troughInset, -troughInset, -troughInset));
    }
}
