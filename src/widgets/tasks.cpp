#include "widgets/tasks.h"
#include "paint/font.h"
#include "paint/side.h"
#include "palette/palette.h"
#include "sdk/fontgroup.h"
#include "sdk/section.h"
#include "widgets/itemstore.h"
#include "widgets/taskpaint.h"
#include "widgets/taskrow.h"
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

// What the settings page previews the font on: the focused task's title, else the first's.
QString previewOf(const std::vector<Client>& tasks)
{
    if (tasks.empty())
        return u"Tasks"_s;
    const auto focused = std::ranges::find_if(tasks, &Client::focused);
    return titleOf(focused == tasks.end() ? tasks.front() : *focused);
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
    connect(this, &ShelfWidget::sideChanged, this, [this] {
        m_tasks = taskOrder(m_clients, !isHorizontal(side()));
        useTitleFont();
    });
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
    // The task height is a column's: a row's buttons are Photon's.
    const int height = isHorizontal(side()) ? smallestTask : m_settings.taskHeight;
    m_buttonHeight = paint::boxHeight(height, title, paint::textFont());
    emit lengthChanged();
    update();
}

int Tasks::minimumHeightForWidth(int width) const
{
    return ::minimumHeight(width, m_counts, m_settings, m_buttonHeight);
}

int Tasks::widthForHeight(int height) const
{
    return taskRowWidth(height, m_counts, m_settings, m_buttonHeight);
}

int Tasks::minimumWidthForHeight(int height) const
{
    return minimumTaskRowWidth(height, m_counts, m_settings, m_buttonHeight);
}

void Tasks::setClients(const std::vector<Client>& clients)
{
    const TaskCounts before = m_counts;
    m_clients = clients;
    m_tasks = taskOrder(clients, !isHorizontal(side()));
    m_counts = countTasks(m_tasks);
    if (m_counts.pinned != before.pinned || m_counts.rows != before.rows
        || m_counts.thumbnails != before.thumbnails)
        emit lengthChanged();
    update();
}

bool Tasks::event(QEvent* event)
{
    if (event->type() != QEvent::ToolTip)
        return ShelfWidget::event(event);
    const auto* help = static_cast<QHelpEvent*>(event);
    const Layout l = layout();
    const std::optional<std::size_t> task = taskAt(l, help->pos());
    if (task && isTitleCut(l.rects[*task], m_tasks[*task], m_buttonHeight, fontMetrics())) {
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
    const TaskLook look { m_buttonHeight, m_settings.themeIcons, m_settings.thumbnailHeight };
    for (std::size_t i = 0; i < m_tasks.size(); ++i) {
        p.setClipRect(l.rects[i] & (m_tasks[i].pinned ? l.tiles : l.rows));
        drawTask(p, l.rects[i], m_tasks[i], l.thumbnails[i], look, m_palette);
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

Tasks::Layout Tasks::layout() const { return isHorizontal(side()) ? rowLayout() : columnLayout(); }

// Pinned tasks come first in m_tasks, so a task's index is also its place in the grid.
Tasks::Layout Tasks::columnLayout() const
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

Tasks::Layout Tasks::rowLayout() const
{
    const TaskRow row = taskRow(size(), m_counts, m_settings, m_buttonHeight);
    Layout l;
    l.tiles = l.rows = rect();
    l.rects = row.tiles;
    l.rects.insert(l.rects.end(), row.buttons.begin(), row.buttons.end());
    l.thumbnails.assign(l.rects.size(), 0);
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
