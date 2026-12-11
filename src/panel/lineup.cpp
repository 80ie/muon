#include "panel/lineup.h"
#include "paint/bevel.h"
#include "paint/titlebar.h"
#include "palette/palette.h"
#include "panel/config.h"
#include "panel/group.h"
#include "panel/order.h"
#include "panel/popout.h"
#include "widgets/catalog.h"
#include "widgets/shelfwidget.h"

#include <QContextMenuEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QScreen>

#include <algorithm>
#include <utility>

using namespace Qt::StringLiterals;

namespace {

// Between the panel and a widget's window the first time it pops out.
constexpr int windowGap = 8;

// The rows and columns of a docked slot that its box takes.
int inset(const ShelfWidget& widget) { return widget.wantsBox() ? paint::boxEdge : 0; }

} // namespace

Lineup::Lineup(const Palette& palette, const Catalog& catalog, const Config& config, Create create,
    std::map<QString, QPoint>& windowPositions, QWidget* parent)
    : QWidget(parent)
    , m_palette(palette)
    , m_catalog(catalog)
    , m_config(config)
    , m_create(std::move(create))
    , m_windowPositions(windowPositions)
{
}

// A window takes its widget with it; the docked ones go with the lineup.
Lineup::~Lineup() = default;

void Lineup::arrange(const QStringList& order, const QStringList& poppedOut)
{
    for (Slot& slot : m_slots)
        if (slot.docked())
            delete slot.widget;
    m_slots.clear();
    for (const QString& id : order)
        m_slots.push_back(make(id));
    relayout();
    liftAll(poppedOut);
    emit widgetsChanged();
}

void Lineup::setSide(Qt::Edge side)
{
    m_side = side;
    for (const Slot& slot : m_slots)
        if (slot.widget)
            slot.widget->setSide(side);
}

void Lineup::setSpacing(int spacing)
{
    m_spacing = spacing;
    for (const Slot& slot : m_slots)
        if (Lineup* inner = Group::lineupOf(slot.widget))
            inner->setSpacing(spacing);
    relayout();
}

void Lineup::setPadding(const QString& id, int padding)
{
    Slot* slot = find(id);
    if (!slot || std::exchange(slot->padding, padding) == padding)
        return;
    reflow();
    emit paddingChanged();
}

void Lineup::setTitlebar(const QString& id, bool on)
{
    Slot* slot = find(id);
    if (!slot || std::exchange(slot->titlebar, on) == on)
        return;
    slot->collapsed = slot->collapsed && on;
    reflow();
}

void Lineup::setCollapsed(const QString& id, bool collapsed)
{
    Slot* slot = find(id);
    collapsed = collapsed && slot && slot->titlebar;
    if (!slot || std::exchange(slot->collapsed, collapsed) == collapsed)
        return;
    reflow();
}

void Lineup::setWorkspaceFont(const paint::FontChoice& font)
{
    m_workspaceFont = font;
    for (const Slot& slot : m_slots)
        if (slot.widget)
            slot.widget->setWorkspaceFont(font);
}

void Lineup::paletteChanged()
{
    update();
    for (const Slot& slot : m_slots) {
        if (slot.widget)
            slot.widget->paletteChanged();
        if (slot.window)
            slot.window->update();
    }
}

void Lineup::paletteSettled()
{
    for (const Slot& slot : m_slots)
        if (slot.widget)
            slot.widget->paletteSettled();
}

void Lineup::makeMissing()
{
    bool made = false;
    for (Slot& slot : m_slots) {
        if (!slot.widget) {
            slot = make(slot.id);
            made = made || slot.widget;
        } else if (Lineup* inner = Group::lineupOf(slot.widget)) {
            inner->makeMissing();
        }
    }
    if (!made)
        return;
    reflow();
    emit widgetsChanged();
}

int Lineup::heightForWidth(int width) const { return column(width).natural; }

int Lineup::minimumHeightForWidth(int width) const { return column(width).minimum; }

bool Lineup::wantsSpare() const
{
    return std::ranges::any_of(m_slots, [](const Slot& slot) {
        return slot.docked() && !slot.shut() && slot.widget->wantsSpare();
    });
}

QString Lineup::name(QStringView id) const
{
    const QString key = id.toString();
    const QString named = m_config.name(key);
    return named.isEmpty() ? m_catalog.name(m_config.typeOf(key)) : named;
}

QStringList Lineup::order() const
{
    QStringList ids;
    for (const Slot& slot : m_slots)
        ids.append(slot.id);
    return ids;
}

ShelfWidget* Lineup::widget(const QString& id) const
{
    const auto slot = std::ranges::find(m_slots, id, &Slot::id);
    return slot == m_slots.end() ? nullptr : slot->widget;
}

void Lineup::put(const QString& id, const QString& before)
{
    const bool made = !find(id);
    if (made) {
        Slot slot = make(id);
        if (!slot.widget)
            return;
        m_slots.push_back(std::move(slot));
    }
    const QStringList order = placed(this->order(), id, before);
    std::ranges::sort(m_slots, { }, [&order](const Slot& slot) { return order.indexOf(slot.id); });
    reflow();
    if (made)
        emit widgetsChanged();
    emit arranged();
}

void Lineup::remove(const QString& id)
{
    const auto slot = std::ranges::find(m_slots, id, &Slot::id);
    if (slot == m_slots.end())
        return;
    if (slot->docked())
        delete slot->widget;
    m_slots.erase(slot);
    reflow();
    emit widgetsChanged();
    emit arranged();
}

void Lineup::popOut(const QString& id)
{
    if (Slot* slot = find(id); slot && slot->docked()) {
        lift(*slot);
        emit arranged();
    }
}

void Lineup::dock(const QString& id)
{
    if (Slot* slot = find(id); slot && slot->window)
        dock(*slot);
}

void Lineup::retitle(const QString& id)
{
    if (const Slot* slot = find(id); slot && slot->window)
        slot->window->setWindowTitle(name(id));
    update();
}

void Lineup::paintEvent(QPaintEvent*)
{
    QPainter p(this);
    QFont bold = paint::font(m_workspaceFont);
    bold.setBold(true);
    const Slot* above = nullptr;
    for (const Slot& slot : m_slots) {
        if (!slot.docked())
            continue;
        if (slot.titlebar)
            paint::titlebar(p, slot.titleRect(), m_palette, name(slot.id), bold, slot.collapsed);
        if (slot.widget->wantsBox() && !slot.shut())
            paint::box(p, slot.rect.adjusted(0, slot.titleHeight(), 0, 0), m_palette);
        if (above && m_spacing > 0)
            paint::rule(p,
                QRect(slot.rect.left(), ruleTop(*above), slot.rect.width(), paint::ruleHeight),
                m_palette);
        above = &slot;
    }
}

void Lineup::resizeEvent(QResizeEvent*) { relayout(); }

void Lineup::mousePressEvent(QMouseEvent* event)
{
    const auto slot = std::ranges::find_if(m_slots, [at = event->pos()](const Slot& slot) {
        return slot.docked() && slot.titlebar && slot.titleRect().contains(at);
    });
    if (event->button() != Qt::LeftButton || slot == m_slots.end()) {
        event->ignore();
        return;
    }
    slot->collapsed = !slot->collapsed;
    reflow();
    emit collapsedChanged(slot->id, slot->collapsed);
}

// A click on no slot is left to the parent.
void Lineup::contextMenuEvent(QContextMenuEvent* event)
{
    const QPoint at = event->pos();
    const auto slot = std::ranges::find_if(
        m_slots, [at](const Slot& slot) { return slot.docked() && slot.rect.contains(at); });
    if (slot == m_slots.end())
        event->ignore();
    else
        emit menuRequested(slot->id, slot->widget->mapFrom(this, at), event->globalPos());
}

int Lineup::Slot::titleHeight() const { return titlebar ? paint::titlebarHeight : 0; }

SlotHeights Lineup::Slot::heights(int width) const
{
    const int title = titleHeight();
    if (shut())
        return { title, title, false };
    const int edge = inset(*widget);
    const int frame = title + 2 * (edge + padding);
    return { frame + widget->heightForWidth(width - 2 * edge),
        frame + widget->minimumHeightForWidth(width - 2 * edge), widget->wantsSpare() };
}

int Lineup::room(const Slot& slot) const { return slot.widget->wantsSpacing() ? m_spacing : 0; }

int Lineup::gap(const Slot& above, const Slot& below) const
{
    return m_spacing > 0 ? room(above) + paint::ruleHeight + room(below) : 0;
}

int Lineup::ruleTop(const Slot& above) const { return above.rect.bottom() + 1 + room(above); }

Lineup::Column Lineup::column(int width) const
{
    Column column;
    const Slot* above = nullptr;
    for (std::size_t i = 0; i < m_slots.size(); ++i) {
        const Slot& slot = m_slots[i];
        if (!slot.docked())
            continue;
        const int gap = above ? this->gap(*above, slot) : 0;
        if (above)
            column.gaps.push_back(gap);
        column.docked.push_back(i);
        column.heights.push_back(slot.heights(width));
        column.natural += gap + column.heights.back().natural;
        column.minimum += gap + column.heights.back().minimum;
        above = &slot;
    }
    if (m_endRoom && above) {
        column.top = room(m_slots[column.docked.front()]);
        column.bottom = room(*above);
    }
    column.natural += column.top + column.bottom;
    column.minimum += column.top + column.bottom;
    return column;
}

void Lineup::relayout()
{
    const Column column = this->column(width());
    const QRect area = rect().adjusted(0, column.top, 0, -column.bottom);
    const std::vector<QRect> rects = layoutSlots(area, column.gaps, column.heights);
    QStringList cut;
    for (const std::size_t i : cutOffSlots(area, rects))
        cut.append(m_slots[column.docked[i]].id);
    if (std::exchange(m_cutOff, cut) != cut)
        emit cutOffChanged();
    for (std::size_t i = 0; i < rects.size(); ++i)
        place(m_slots[column.docked[i]], rects[i]);
    update();
}

// Gives the docked `slot` the rectangle `r`, and its widget the inside of the slot's box.
void Lineup::place(Slot& slot, const QRect& r)
{
    const int edge = inset(*slot.widget);
    slot.rect = r;
    QRect inside
        = r.adjusted(edge, edge + slot.padding + slot.titleHeight(), -edge, -edge - slot.padding);
    // A hidden widget keeps the height it would have, for a window it pops out into.
    if (slot.shut())
        inside.setHeight(slot.widget->heightForWidth(inside.width()));
    slot.widget->setGeometry(inside);
    // Qt holds a hidden widget's resize event until it is shown, and an item popping out of the
    // group needs its place now.
    if (Lineup* inner = Group::lineupOf(slot.widget)) {
        inner->setGeometry(QRect(QPoint(), inside.size()));
        inner->relayout();
    }
    slot.widget->setVisible(!slot.shut());
}

void Lineup::reflow()
{
    relayout();
    emit heightChanged();
}

// A slot for `id`, holding a new widget unless the widget cannot run here.
Lineup::Slot Lineup::make(const QString& id)
{
    Slot slot;
    slot.id = id;
    if (m_config.typeOf(id) != u"separator"_s)
        slot.padding = m_config.padding(id);
    slot.titlebar = m_config.titlebar(id);
    slot.collapsed = slot.titlebar && m_config.collapsed(id);
    slot.widget = m_config.typeOf(id) == groupType ? makeGroup(id) : m_create(id, this);
    if (slot.widget) {
        connect(slot.widget, &ShelfWidget::heightChanged, this, &Lineup::reflow);
        slot.widget->setSide(m_side);
        slot.widget->setWorkspaceFont(m_workspaceFont);
        slot.widget->show();
    }
    return slot;
}

Lineup::Slot* Lineup::find(const QString& id)
{
    const auto slot = std::ranges::find(m_slots, id, &Slot::id);
    return slot == m_slots.end() ? nullptr : &*slot;
}

// The first time, the window opens beside the panel, level with the slot as far as the screen
// allows.
void Lineup::lift(Slot& slot)
{
    const QRect panel = window()->geometry();
    const QRect docked(slot.widget->mapToGlobal(QPoint(0, 0)), slot.widget->size());
    slot.window = std::make_unique<PopOut>(*slot.widget, name(slot.id), docked.width(), m_palette);
    PopOut& window = *slot.window;
    const QString id = slot.id;
    // Queued, so that the window is not deleted inside its own close event.
    connect(&window, &PopOut::closing, this, [this, id] { dock(id); }, Qt::QueuedConnection);
    connect(&window, &PopOut::settled, this, [this, id](QPoint at) {
        m_windowPositions[id] = at;
        emit arranged();
    });
    connect(&window, &PopOut::menuRequested, this,
        [this, id](QPoint at, QPoint global) { emit menuRequested(id, at, global); });
    // The place is the frame's, as pos() reads it back. Qt takes it so only for a window it has
    // yet to make; one made already goes by its inside, which fvwm put 11 pixels low.
    QPoint at = docked.topLeft();
    if (const auto remembered = m_windowPositions.find(id); remembered != m_windowPositions.end()) {
        at = remembered->second;
    } else {
        const QRect bounds = screen()->geometry();
        at.setX(m_side == Qt::LeftEdge ? panel.right() + 1 + windowGap
                                       : panel.left() - windowGap - window.width());
        at.setY(std::clamp(at.y(), bounds.top(), bounds.bottom() + 1 - window.height()));
    }
    window.move(at);
    window.show();
    reflow();
}

void Lineup::dock(Slot& slot)
{
    m_windowPositions[slot.id] = slot.window->pos();
    slot.widget->setParent(this);
    slot.widget->show();
    slot.window.reset();
    reflow();
    emit arranged();
}
