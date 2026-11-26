#include "widgets/tasks.h"
#include "paint/bevel.h"
#include "paint/font.h"
#include "palette/palette.h"
#include "sdk/fontgroup.h"
#include "sdk/section.h"
#include "widgets/itemstore.h"
#include "x11/appicons.h"
#include "x11/requests.h"
#include "x11/thumbnails.h"
#include "x11/trace.h"
#include "x11/windowmodel.h"

#include <QCheckBox>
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

// The button height that the icon slot below is placed for; a taller button centres it.
constexpr int photonButtonHeight = 22;
// A row's icon slot from the button's top left, and where its title begins.
constexpr QRect iconSlot(5, 1, 24, 18);
constexpr int titleLeft = 33;
// The title's distance from the button's right edge: both rings and 4 px clear.
constexpr int titleRight = 6;

struct Parts {
    QRect icon;
    // Empty where the button shows no title.
    QRect title;
};

QString titleOf(const Client& client)
{
    return client.title.isEmpty() ? u"(untitled)"_s : client.title;
}

// What the settings page previews the font on: the focused task's title, else the first's.
QString previewOf(const std::vector<Client>& tasks)
{
    if (tasks.empty())
        return u"Tasks"_s;
    const auto focused = std::ranges::find_if(tasks, &Client::focused);
    return titleOf(focused == tasks.end() ? tasks.front() : *focused);
}

bool showsTitle(const QRect& tile) { return tile.width() >= 2 * tile.height(); }

Parts rowParts(const QRect& button, int buttonHeight)
{
    const int left = button.left() + titleLeft;
    const int lower = (buttonHeight - photonButtonHeight) / 2;
    return { iconSlot.translated(button.left(), button.top() + lower),
        QRect(left, button.top(), button.right() + 1 - titleRight - left, buttonHeight) };
}

// The icon is three quarters of the tile's height, as Photon's 24 in 32, and centred when the
// tile shows no title.
Parts tileParts(const QRect& button)
{
    const int size = button.height() * 3 / 4;
    const int inset = (button.height() - size) / 2;
    const bool titled = showsTitle(button);
    const QRect icon(button.left() + (titled ? inset : (button.width() - size) / 2),
        button.top() + inset, size, size);
    if (!titled)
        return { icon, QRect() };
    const int left = icon.right() + 1 + inset;
    return { icon,
        QRect(left, button.top(), button.right() + 1 - titleRight - left, button.height()) };
}

Parts partsOf(const QRect& button, bool tile, int buttonHeight)
{
    return tile ? tileParts(button) : rowParts(button, buttonHeight);
}

void drawButton(QPainter& p, const QRect& r, const Client& client, const Palette& palette)
{
    paint::taskButton(p, r, palette, client.focused);
    if (client.minimized)
        paint::minimizedMark(p, r, palette);
}

// The icon that fits `box` in the screen's pixels is drawn as it is, centred; one that does not
// is scaled down. A theme icon is rendered to fit.
void drawIcon(QPainter& p, const Client& client, const QRect& box, bool themeIcons)
{
    const qreal ratio = p.device()->devicePixelRatioF();
    const QSize room(qRound(box.width() * ratio), qRound(box.height() * ratio));
    QImage icon = prefersThemeIcon(client, room, themeIcons)
        ? appIcon(client.themeIcon).pixmap(room, 1).toImage()
        : iconFor(client.icons, room);
    if (icon.width() > room.width() || icon.height() > room.height())
        icon = icon.scaled(room, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    icon.setDevicePixelRatio(ratio);
    const QPointF spare((room.width() - icon.width()) / 2, (room.height() - icon.height()) / 2);
    p.drawImage(QPointF(box.topLeft()) + spare / ratio, icon);
}

// Cut to the box's width and centred in its height.
void drawTitle(QPainter& p, const QRect& box, const Client& client, const Palette& palette)
{
    const QFontMetrics metrics = p.fontMetrics();
    p.setPen(palette.ink);
    p.drawText(box.left(), box.top() + (box.height() + metrics.capHeight()) / 2,
        paint::elided(titleOf(client), metrics, box.width()));
}

// Scaled to cover `box`'s width and `height` pixels, top first, so that a box shorter than
// `height` crops the capture rather than squashing it. Scaled in the screen's pixels.
void drawCropped(QPainter& p, const QImage& image, const QRect& box, int height)
{
    const qreal ratio = p.device()->devicePixelRatio();
    const double scale
        = ratio * std::max(double(box.width()) / image.width(), double(height) / image.height());
    QImage scaled = image.scaled(qRound(image.width() * scale), qRound(image.height() * scale),
        Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    scaled.setDevicePixelRatio(ratio);
    const int width = qRound(scaled.deviceIndependentSize().width());
    p.save();
    p.setClipRect(box, Qt::IntersectClip);
    p.drawImage(box.left() + (box.width() - width) / 2, box.top(), scaled);
    p.restore();
}

// In its button below the title, `height` tall, in an outline.
void drawThumbnail(QPainter& p, const QRect& button, const Client& client, int height, int full,
    const Palette& palette)
{
    const QRect box(button.left() + thumbnailSide,
        button.bottom() + 1 - thumbnailBelow - height - 2, button.width() - 2 * thumbnailSide,
        height + 2);
    p.setPen(palette.outline);
    p.drawRect(box.adjusted(0, 0, -1, -1));
    drawCropped(p, client.thumbnail, box.adjusted(1, 1, -1, -1), full);
}

} // namespace

Tasks::Tasks(const Palette& palette, ItemStore* store, WindowModel* model, QWidget* parent)
    : ShelfWidget(parent)
    , m_palette(palette)
    , m_store(store)
    , m_settings(readTaskSettings(*store))
    , m_model(model)
{
    useTitleFont();
    connect(this, &ShelfWidget::workspaceFontChanged, this, &Tasks::useTitleFont);
    if (m_model) {
        connect(m_model, &WindowModel::changed, this, [this] { setClients(m_model->shown()); });
        setClients(m_model->shown());
    }
}

QString Tasks::id() const { return u"tasks"_s; }

int Tasks::heightForWidth(int width) const
{
    return naturalHeight(width, m_counts, m_settings, m_buttonHeight);
}

QWidget* Tasks::settingsPage()
{
    auto* page = new Sections(m_palette);
    auto* options = new Section(u"Display Options"_s, m_palette);
    auto* rows = new Rows;
    options->body()->addLayout(rows);
    const auto spinBox = [options, rows](const QString& label, int value, int least, int most,
                             const QString& help = { }) {
        auto* box = new QSpinBox(options);
        box->setRange(least, most);
        box->setValue(value);
        box->setSuffix(u" px"_s);
        box->setToolTip(help);
        rows->add(label, box);
        return box;
    };
    auto* task = spinBox(u"Task height:"_s, m_settings.taskHeight, smallestTask, largestTask,
        u"Height of open tasks (requires vertical panel)"_s);
    auto* tile = spinBox(u"Pinned height:"_s, m_settings.tile, smallestTile, largestTile,
        u"Height of pinned tiles"_s);
    const int least = rowHeight(m_buttonHeight);
    auto* thumbnail
        = spinBox(u"Thumbnail height:"_s, m_settings.thumbnailHeight, least, largestCapture);
    auto* floor
        = spinBox(u"Thumbnail minimum:"_s, m_settings.thumbnailFloor, least, largestCapture);
    auto* themeIcons = new QCheckBox(u"Theme icons"_s, options);
    themeIcons->setChecked(m_settings.themeIcons);
    themeIcons->setToolTip(u"Prefer theme icons?"_s);
    rows->add(themeIcons);
    auto* title = new FontGroup(m_palette);
    title->setBase(workspaceFont());
    title->setParts(m_settings.titleFont);
    title->setPreview(previewOf(m_tasks));
    page->add(options);
    page->add(title, 1);
    const auto chosen = [this, task, tile, thumbnail, floor, themeIcons, title] {
        setSettings({ .taskHeight = task->value(),
            .tile = tile->value(),
            .thumbnailHeight = thumbnail->value(),
            .thumbnailFloor = floor->value(),
            .themeIcons = themeIcons->isChecked(),
            .titleFont = title->parts() });
        thumbnail->setMinimum(rowHeight(m_buttonHeight));
        floor->setMinimum(rowHeight(m_buttonHeight));
    };
    for (QSpinBox* box : { task, tile, thumbnail, floor })
        connect(box, &QSpinBox::valueChanged, this, chosen);
    connect(themeIcons, &QCheckBox::toggled, this, chosen);
    connect(title, &FontGroup::chosen, this, chosen);
    connect(this, &ShelfWidget::workspaceFontChanged, title, &FontGroup::setBase);
    return page;
}

void Tasks::setSettings(const TaskSettings& settings)
{
    m_settings = settings;
    useTitleFont();
    QVariantMap values { { u"taskHeight"_s, settings.taskHeight }, { u"tile"_s, settings.tile },
        { u"thumbnail"_s, settings.thumbnailHeight }, { u"floor"_s, settings.thumbnailFloor },
        { u"themeIcons"_s, settings.themeIcons } };
    values.insert(fontValues(u"title"_s, settings.titleFont));
    m_store->set(values);
}

void Tasks::useTitleFont()
{
    const QFont title = paint::font(paint::filled(m_settings.titleFont, workspaceFont()));
    setFont(title);
    m_buttonHeight = paint::boxHeight(m_settings.taskHeight, title, paint::textFont());
    emit heightChanged();
    update();
}

int Tasks::minimumHeightForWidth(int width) const
{
    return ::minimumHeight(width, m_counts, m_settings, m_buttonHeight);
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
    if (task && isCut(l.rects[*task], m_tasks[*task])) {
        // A tooltip renders anything that looks like markup, and any program can set a title.
        QToolTip::showText(help->globalPos(), Qt::convertFromPlainText(titleOf(m_tasks[*task])),
            this, l.rects[*task]);
    } else {
        QToolTip::hideText();
        event->ignore();
    }
    return true;
}

void Tasks::paintEvent(QPaintEvent*)
{
    const Layout l = layout();
    QPainter p(this);
    p.fillRect(rect(), m_palette.face);
    for (std::size_t i = 0; i < m_tasks.size(); ++i) {
        p.setClipRect(m_tasks[i].pinned ? l.tiles : l.rows);
        paintTask(p, l, i);
    }
    qCInfo(traceX, "%.3f tasks painted %zu", traceClock(), m_tasks.size());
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

void Tasks::addMenuEntries(QMenu& menu, QPoint at)
{
    const std::optional<std::size_t> task = taskAt(layout(), at);
    if (!m_model || !task)
        return;
    const Client& client = m_tasks[*task];
    const quint32 window = client.window;
    const XConnection* x = &m_model->connection();
    menu.addAction(client.pinned ? u"Unpin"_s : u"Pin"_s, this,
        [x, window, pin = !client.pinned] { setClientPinned(*x, window, pin); });
    menu.addSeparator();
    if (client.minimized)
        menu.addAction(u"Restore"_s, this, [x, window] { activateClient(*x, window); });
    else
        menu.addAction(u"Minimize"_s, this, [x, window] { minimizeClient(*x, window); });
    menu.addAction(client.maximized ? u"Unmaximize"_s : u"Maximize"_s, this,
        [x, window, maximize = !client.maximized] { setClientMaximized(*x, window, maximize); });
    menu.addSeparator();
    menu.addAction(u"Close"_s, this, [x, window] { closeClient(*x, window); });
}

void Tasks::wheelEvent(QWheelEvent* event)
{
    const int range = layout().scrollRange;
    if (range == 0) {
        event->ignore();
        return;
    }
    const int scroll = std::clamp(m_scroll, 0, range)
        - event->angleDelta().y() * rowHeight(m_buttonHeight) / 120;
    m_scroll = std::clamp(scroll, 0, range);
    update();
}

// Pinned tasks come first in m_tasks, so a task's index is also its place in the grid.
Tasks::Layout Tasks::layout() const
{
    const TaskFit fit = fitTasks(size(), m_counts, m_settings, m_buttonHeight);
    const TaskAreas areas = taskAreas(size(), m_counts, m_settings);
    const std::vector<QRect> tiles = tileRects(m_counts.pinned, width(), m_settings.tile);
    Layout l;
    l.tiles = areas.tiles;
    l.rows = areas.rows;
    l.scrollRange = std::max(0, fit.listHeight - l.rows.height());
    const std::vector<quint32> kept = keptThumbnails(m_tasks, fit.thumbnails);
    int y = l.rows.top() - std::clamp(m_scroll, 0, l.scrollRange);
    for (std::size_t i = 0; i < m_tasks.size(); ++i) {
        if (m_tasks[i].pinned) {
            l.rects.push_back(tiles[i].translated(l.tiles.topLeft()));
            l.thumbnails.push_back(0);
            continue;
        }
        const bool shows = std::ranges::find(kept, m_tasks[i].window) != kept.end();
        const int thumbnail = shows ? fit.thumbnailHeight : 0;
        const int height = m_buttonHeight + (shows ? thumbnailPadding + thumbnail : 0);
        l.rects.emplace_back(1, y + 1, width() - 2, height);
        l.thumbnails.push_back(thumbnail);
        y += height + 1;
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

// Whether the title is not all there to be read: cut, or not shown.
bool Tasks::isCut(const QRect& button, const Client& client) const
{
    const QRect title = partsOf(button, client.pinned, m_buttonHeight).title;
    return title.isEmpty() || fontMetrics().horizontalAdvance(titleOf(client)) > title.width();
}

void Tasks::paintTask(QPainter& p, const Layout& layout, std::size_t task) const
{
    const Client& client = m_tasks[task];
    const QRect r = layout.rects[task];
    const Parts parts = partsOf(r, client.pinned, m_buttonHeight);
    drawButton(p, r, client, m_palette);

    const QRect icon = parts.icon.translated(client.focused ? 1 : 0, 0);
    if (!client.icons.empty() || !client.themeIcon.isEmpty()) {
        drawIcon(p, client, icon, m_settings.themeIcons);
    } else if (client.pinned) {
        p.setPen(m_palette.ink);
        p.drawText(icon, Qt::AlignCenter, client.title.isEmpty() ? u"?"_s : client.title.left(1));
    }
    if (!parts.title.isEmpty())
        drawTitle(p, parts.title, client, m_palette);
    if (const int thumbnail = layout.thumbnails[task]; thumbnail > 0)
        drawThumbnail(p, r, client, thumbnail, m_settings.thumbnailHeight, m_palette);
}
