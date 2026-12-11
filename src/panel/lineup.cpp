#include "panel/lineup.h"
#include "paint/bevel.h"
#include "paint/titlebar.h"
#include "palette/palette.h"
#include "panel/config.h"
#include "panel/layout.h"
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
    for (Slot& slot : m_slots)
        if (slot.docked() && poppedOut.contains(slot.id))
            lift(slot);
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
    relayout();
}

void Lineup::setPadding(const QString& id, int padding)
{
    Slot* slot = find(id);
    if (!slot || std::exchange(slot->padding, padding) == padding)
        return;
    relayout();
    emit paddingChanged();
}

void Lineup::setTitlebar(const QString& id, bool on)
{
    Slot* slot = find(id);
    if (!slot || std::exchange(slot->titlebar, on) == on)
        return;
    slot->collapsed = slot->collapsed && on;
    relayout();
}

void Lineup::setCollapsed(const QString& id, bool collapsed)
{
    Slot* slot = find(id);
    collapsed = collapsed && slot && slot->titlebar;
    if (!slot || std::exchange(slot->collapsed, collapsed) == collapsed)
        return;
    relayout();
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
        }
    }
    if (!made)
        return;
    relayout();
    emit widgetsChanged();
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

QStringList Lineup::poppedOut() const
{
    QStringList ids;
    for (const Slot& slot : m_slots)
        if (slot.window)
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
    relayout();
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
    relayout();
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
    relayout();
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

int Lineup::room(const Slot& slot) const { return slot.widget->wantsSpacing() ? m_spacing : 0; }

int Lineup::gap(const Slot& above, const Slot& below) const
{
    return m_spacing > 0 ? room(above) + paint::ruleHeight + room(below) : 0;
}

int Lineup::ruleTop(const Slot& above) const { return above.rect.bottom() + 1 + room(above); }

void Lineup::relayout()
{
    std::vector<Slot*> docked;
    for (Slot& slot : m_slots)
        if (slot.docked())
            docked.push_back(&slot);
    QRect area = rect();
    if (!docked.empty())
        area.adjust(0, room(*docked.front()), 0, -room(*docked.back()));
    std::vector<int> gaps;
    std::vector<SlotHeights> heights;
    for (std::size_t i = 0; i < docked.size(); ++i) {
        const ShelfWidget* widget = docked[i]->widget;
        const int edge = inset(*widget);
        const int padding = docked[i]->padding;
        const int title = docked[i]->titleHeight();
        const int inner = area.width() - 2 * edge;
        if (i > 0)
            gaps.push_back(gap(*docked[i - 1], *docked[i]));
        if (docked[i]->shut()) {
            heights.push_back({ title, title, false });
            continue;
        }
        heights.push_back({ title + widget->heightForWidth(inner) + 2 * (edge + padding),
            title + widget->minimumHeightForWidth(inner) + 2 * (edge + padding),
            widget->wantsSpare() });
    }
    const std::vector<QRect> rects = layoutSlots(area, gaps, heights);
    QStringList cut;
    for (const std::size_t i : cutOffSlots(area, rects))
        cut.append(docked[i]->id);
    if (std::exchange(m_cutOff, cut) != cut)
        emit cutOffChanged();
    for (std::size_t i = 0; i < rects.size(); ++i) {
        Slot& slot = *docked[i];
        const int edge = inset(*slot.widget);
        const int top = edge + slot.padding + slot.titleHeight();
        slot.rect = rects[i];
        QRect inside = rects[i].adjusted(edge, top, -edge, -edge - slot.padding);
        // A hidden widget keeps the height it would have, for a window it pops out into.
        if (slot.shut())
            inside.setHeight(slot.widget->heightForWidth(inside.width()));
        slot.widget->setGeometry(inside);
        slot.widget->setVisible(!slot.shut());
    }
    update();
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
    slot.widget = m_create(id, this);
    if (slot.widget) {
        connect(slot.widget, &ShelfWidget::heightChanged, this, &Lineup::relayout);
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
    relayout();
}

void Lineup::dock(Slot& slot)
{
    m_windowPositions[slot.id] = slot.window->pos();
    slot.widget->setParent(this);
    slot.widget->show();
    slot.window.reset();
    relayout();
    emit arranged();
}
