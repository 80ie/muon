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

#include <algorithm>
#include <utility>

using namespace Qt::StringLiterals;

namespace {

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
    const bool turns = isHorizontal(side) != isHorizontal(m_side);
    m_side = side;
    for (const Slot& slot : m_slots)
        if (slot.widget)
            slot.widget->setSide(slot.window ? windowSide() : side);
    if (turns)
        relayout();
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
    // A titlebar in a row is as long as its name.
    reflow();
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

int Lineup::naturalLength(int thickness) const { return line(thickness).natural; }

int Lineup::minimumLength(int thickness) const { return line(thickness).minimum; }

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

void Lineup::retitle(const QString& id)
{
    if (const Slot* slot = find(id); slot && slot->window)
        slot->window->setWindowTitle(name(id));
    reflow();
}

void Lineup::paintEvent(QPaintEvent*)
{
    QPainter p(this);
    const QFont bold = titleFont();
    const Qt::Orientation rule = isHorizontal(m_side) ? Qt::Vertical : Qt::Horizontal;
    const Slot* above = nullptr;
    for (const Slot& slot : m_slots) {
        if (!slot.docked())
            continue;
        if (slot.titlebar)
            paint::titlebar(
                p, turned(titleRect(slot)), m_palette, name(slot.id), bold, slot.collapsed);
        if (slot.widget->wantsBox() && !slot.shut())
            paint::box(p, turned(slot.rect.adjusted(0, titleLength(slot), 0, 0)), m_palette);
        if (above && m_spacing > 0) {
            const QRect r(
                slot.rect.left(), ruleStart(*above), slot.rect.width(), paint::ruleHeight);
            paint::rule(p, turned(r), m_palette, rule);
        }
        above = &slot;
    }
}

void Lineup::resizeEvent(QResizeEvent*) { relayout(); }

void Lineup::mousePressEvent(QMouseEvent* event)
{
    const auto slot = std::ranges::find_if(m_slots, [this, at = event->pos()](const Slot& slot) {
        return slot.docked() && slot.titlebar && turned(titleRect(slot)).contains(at);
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
    const auto slot = std::ranges::find_if(m_slots,
        [this, at](const Slot& slot) { return slot.docked() && turned(slot.rect).contains(at); });
    if (slot == m_slots.end())
        event->ignore();
    else
        emit menuRequested(slot->id, slot->widget->mapFrom(this, at), event->globalPos());
}

QFont Lineup::titleFont() const
{
    QFont bold = paint::font(m_workspaceFont);
    bold.setBold(true);
    return bold;
}

int Lineup::titleLength(const Slot& slot) const
{
    if (!slot.titlebar)
        return 0;
    return isHorizontal(m_side) ? paint::titlebarLength(name(slot.id), titleFont())
                                : paint::titlebarHeight;
}

SlotLengths Lineup::asked(const ShelfWidget& widget, int thickness) const
{
    if (isHorizontal(m_side))
        return { widget.widthForHeight(thickness), widget.minimumWidthForHeight(thickness),
            widget.wantsSpare() };
    return { widget.heightForWidth(thickness), widget.minimumHeightForWidth(thickness),
        widget.wantsSpare() };
}

SlotLengths Lineup::lengths(const Slot& slot, int thickness) const
{
    const int title = titleLength(slot);
    if (slot.shut())
        return { title, title, false };
    const int edge = inset(*slot.widget);
    const int frame = title + 2 * (edge + slot.padding);
    const SlotLengths inside = asked(*slot.widget, thickness - 2 * edge);
    return { frame + inside.natural, frame + inside.minimum, inside.wantsSpare };
}

int Lineup::room(const Slot& slot) const { return slot.widget->wantsSpacing() ? m_spacing : 0; }

int Lineup::gap(const Slot& above, const Slot& below) const
{
    return m_spacing > 0 ? room(above) + paint::ruleHeight + room(below) : 0;
}

int Lineup::ruleStart(const Slot& above) const { return above.rect.bottom() + 1 + room(above); }

Lineup::Line Lineup::line(int thickness) const
{
    Line line;
    const Slot* above = nullptr;
    for (std::size_t i = 0; i < m_slots.size(); ++i) {
        const Slot& slot = m_slots[i];
        if (!slot.docked())
            continue;
        const int gap = above ? this->gap(*above, slot) : 0;
        if (above)
            line.gaps.push_back(gap);
        line.docked.push_back(i);
        line.lengths.push_back(lengths(slot, thickness));
        line.natural += gap + line.lengths.back().natural;
        line.minimum += gap + line.lengths.back().minimum;
        above = &slot;
    }
    if (m_endRoom && above) {
        line.start = room(m_slots[line.docked.front()]);
        line.end = room(*above);
    }
    line.natural += line.start + line.end;
    line.minimum += line.start + line.end;
    return line;
}

void Lineup::relayout()
{
    const QRect whole = turned(rect());
    const Line line = this->line(whole.width());
    const QRect area = whole.adjusted(0, line.start, 0, -line.end);
    const std::vector<QRect> rects = layoutSlots(area, line.gaps, line.lengths);
    QStringList cut;
    for (const std::size_t i : cutOffSlots(area, rects))
        cut.append(m_slots[line.docked[i]].id);
    if (std::exchange(m_cutOff, cut) != cut)
        emit cutOffChanged();
    for (std::size_t i = 0; i < rects.size(); ++i)
        place(m_slots[line.docked[i]], rects[i]);
    update();
}

// Gives the docked `slot` the rectangle `r`, in a column's coordinates, and its widget the inside
// of the slot's box.
void Lineup::place(Slot& slot, const QRect& r)
{
    const int edge = inset(*slot.widget);
    slot.rect = r;
    QRect inside
        = r.adjusted(edge, edge + slot.padding + titleLength(slot), -edge, -edge - slot.padding);
    // A hidden widget keeps the length it would have, for a window it pops out into.
    if (slot.shut())
        inside.setHeight(asked(*slot.widget, inside.width()).natural);
    slot.widget->setGeometry(turned(inside));
    // Qt holds a hidden widget's resize event until it is shown, and an item popping out of the
    // group needs its place now.
    if (Lineup* inner = Group::lineupOf(slot.widget)) {
        inner->setGeometry(QRect(QPoint(), slot.widget->size()));
        inner->relayout();
    }
    slot.widget->setVisible(!slot.shut());
}

void Lineup::reflow()
{
    relayout();
    emit lengthChanged();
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
        connect(slot.widget, &ShelfWidget::lengthChanged, this, &Lineup::reflow);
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
