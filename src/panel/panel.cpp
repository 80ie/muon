#include "panel/panel.h"
#include "paint/bevel.h"
#include "paint/font.h"
#include "palette/palette.h"
#include "panel/layout.h"
#include "panel/order.h"
#include "panel/popout.h"
#include "widgets/catalog.h"
#include "widgets/shelfwidget.h"

#include <QContextMenuEvent>
#include <QGuiApplication>
#include <QMenu>
#include <QMouseEvent>
#include <QPainter>
#include <QScreen>
#include <QTransform>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace {

// Between the panel and a widget's window the first time it pops out.
constexpr int windowGap = 8;
// An edited palette changes many times a second, and another program takes each color slowly.
constexpr int settleMs = 300;

// The rows and columns of a docked slot that the panel's box takes.
int inset(const ShelfWidget& widget) { return widget.wantsBox() ? paint::boxEdge : 0; }

} // namespace

Panel::Panel(const Palette& palette, const Catalog& catalog, const Config& config,
    QStringList offered, Create create)
    : QWidget(nullptr, Qt::FramelessWindowHint | Qt::WindowDoesNotAcceptFocus)
    , m_palette(palette)
    , m_catalog(catalog)
    , m_config(config)
    , m_offered(std::move(offered))
    , m_create(std::move(create))
    , m_dock(winId())
{
    setWindowTitle(u"jian"_s);
    setFont(paint::textFont());
    m_grip.setCursor(Qt::SplitHCursor);
    m_settle.setSingleShot(true);
    m_settle.setInterval(settleMs);
    connect(&m_settle, &QTimer::timeout, this, [this] {
        for (const Slot& slot : m_slots)
            if (slot.widget)
                slot.widget->paletteSettled();
    });
    connect(QGuiApplication::primaryScreen(), &QScreen::geometryChanged, this,
        [this] { place(width()); });
}

// A window takes its widget with it; the docked ones go with the panel.
Panel::~Panel() = default;

QStringList Panel::fitting() const
{
    QStringList placed;
    for (const QString& key : order())
        placed.append(m_config.typeOf(key));
    return m_catalog.fitting(u"side", m_offered, placed);
}

void Panel::setOffered(QStringList offered)
{
    m_offered = std::move(offered);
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

QString Panel::name(QStringView id) const
{
    const QString key = id.toString();
    const QString named = m_config.name(key);
    return named.isEmpty() ? m_catalog.name(m_config.typeOf(key)) : named;
}

void Panel::arrange(const QStringList& order, const QStringList& poppedOut)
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

void Panel::setWindowPositions(const std::map<QString, QPoint>& positions)
{
    m_windowPositions = positions;
}

void Panel::setSide(Qt::Edge side)
{
    m_side = side;
    for (const Slot& slot : m_slots)
        if (slot.widget)
            slot.widget->setSide(side);
    place(width());
    m_grip.setGeometry(frameRect());
    relayout();
    update();
}

void Panel::setWidth(int width) { place(width); }

void Panel::setSpacing(int spacing)
{
    m_spacing = spacing;
    relayout();
}

void Panel::setPadding(const QString& id, int padding)
{
    Slot* slot = find(id);
    if (!slot || std::exchange(slot->padding, padding) == padding)
        return;
    relayout();
    emit paddingChanged();
}

void Panel::setWorkspaceFont(const paint::FontChoice& font)
{
    m_workspaceFont = font;
    for (const Slot& slot : m_slots)
        if (slot.widget)
            slot.widget->setWorkspaceFont(font);
}

void Panel::paletteChanged()
{
    update();
    for (const Slot& slot : m_slots) {
        if (slot.widget)
            slot.widget->paletteChanged();
        if (slot.window)
            slot.window->update();
    }
    m_settle.start();
}

QStringList Panel::order() const
{
    QStringList ids;
    for (const Slot& slot : m_slots)
        ids.append(slot.id);
    return ids;
}

ShelfWidget* Panel::widget(const QString& id) const
{
    const auto slot = std::ranges::find(m_slots, id, &Slot::id);
    return slot == m_slots.end() ? nullptr : slot->widget;
}

QStringList Panel::poppedOut() const
{
    QStringList ids;
    for (const Slot& slot : m_slots)
        if (slot.window)
            ids.append(slot.id);
    return ids;
}

void Panel::popOut(const QString& id)
{
    if (Slot* slot = find(id); slot && slot->docked()) {
        lift(*slot);
        emit arranged();
    }
}

void Panel::dock(const QString& id)
{
    if (Slot* slot = find(id); slot && slot->window)
        dock(*slot);
}

void Panel::retitle(const QString& id)
{
    if (const Slot* slot = find(id); slot && slot->window)
        slot->window->setWindowTitle(name(id));
    emit renamed(id);
}

void Panel::paintEvent(QPaintEvent*)
{
    QPainter p(this);
    p.fillRect(rect(), m_palette.tone(0));
    paint::frame(p, frameRect(), m_palette);
    const Slot* above = nullptr;
    for (const Slot& slot : m_slots) {
        if (!slot.docked())
            continue;
        if (slot.widget->wantsBox())
            paint::box(p, slot.rect, m_palette);
        if (above && m_spacing > 0)
            paint::rule(p,
                QRect(slot.rect.left(), ruleTop(*above), slot.rect.width(), paint::ruleHeight),
                m_palette);
        above = &slot;
    }
}

void Panel::resizeEvent(QResizeEvent*)
{
    m_grip.setGeometry(frameRect());
    relayout();
}

// Presses on the frame land on m_grip, which passes them up unhandled.
void Panel::mousePressEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton && frameRect().contains(event->position().toPoint()))
        m_drag = Drag { qRound(event->globalPosition().x()), width() };
}

void Panel::mouseMoveEvent(QMouseEvent* event)
{
    if (!m_drag)
        return;
    const int moved = qRound(event->globalPosition().x()) - m_drag->fromX;
    place(m_drag->width + (m_side == Qt::RightEdge ? -moved : moved));
}

void Panel::mouseReleaseEvent(QMouseEvent* event)
{
    if (event->button() != Qt::LeftButton || !m_drag)
        return;
    const bool resized = width() != m_drag->width;
    m_drag.reset();
    if (resized)
        emit widthDragged(width());
}

void Panel::contextMenuEvent(QContextMenuEvent* event)
{
    const QPoint at = event->pos();
    const auto slot = std::ranges::find_if(
        m_slots, [at](const Slot& slot) { return slot.docked() && slot.rect.contains(at); });
    if (slot == m_slots.end())
        showMenu({ }, { }, event->globalPos());
    else
        showMenu(slot->id, slot->widget->mapFrom(this, at), event->globalPos());
}

void Panel::showMenu(const QString& id, QPoint at, QPoint global)
{
    auto* menu = new QMenu(this);
    menu->setAttribute(Qt::WA_DeleteOnClose);
    menu->addAction(u"Settings…"_s, this, [this, id] { emit settingsRequested(id); });
    if (const Slot* slot = find(id)) {
        if (slot->window)
            menu->addAction(u"Dock"_s, this, [this, id] { dock(id); });
        else
            menu->addAction(u"Pop out"_s, this, [this, id] { popOut(id); });
        menu->addAction(u"Remove"_s, this, [this, id] { remove(id); });
        menu->addSeparator();
        const qsizetype before = menu->actions().size();
        slot->widget->addMenuEntries(*menu, at);
        if (menu->actions().size() > before)
            menu->addSeparator();
    } else {
        menu->addSeparator();
    }
    menu->addAction(u"Quit"_s, this, &Panel::quitRequested);
    menu->popup(global);
}

QRect Panel::slotArea() const
{
    return rect().adjusted(m_side == Qt::RightEdge ? paint::frameWidth : 0, 0,
        m_side == Qt::LeftEdge ? -paint::frameWidth : 0, 0);
}

QRect Panel::frameRect() const
{
    const int x = m_side == Qt::RightEdge ? 0 : width() - paint::frameWidth;
    return QRect(x, 0, paint::frameWidth, height());
}

void Panel::place(int width)
{
    const QScreen* screen = QGuiApplication::primaryScreen();
    const QRect bounds = screen->geometry();
    width = std::clamp(width, narrowestPanel, widestPanel);
    const int x = m_side == Qt::LeftEdge ? bounds.left() : bounds.right() + 1 - width;
    const QRect docked(x, bounds.top(), width, bounds.height());
    setGeometry(docked);
    const QTransform device = QTransform::fromScale(devicePixelRatio(), devicePixelRatio());
    m_dock.setStrut(m_side, device.mapRect(docked), device.mapRect(screen->virtualGeometry()));
}

int Panel::room(const Slot& slot) const { return slot.widget->wantsSpacing() ? m_spacing : 0; }

int Panel::gap(const Slot& above, const Slot& below) const
{
    return m_spacing > 0 ? room(above) + paint::ruleHeight + room(below) : 0;
}

int Panel::ruleTop(const Slot& above) const { return above.rect.bottom() + 1 + room(above); }

void Panel::relayout()
{
    std::vector<Slot*> docked;
    for (Slot& slot : m_slots)
        if (slot.docked())
            docked.push_back(&slot);
    QRect area = slotArea();
    if (!docked.empty())
        area.adjust(0, room(*docked.front()), 0, -room(*docked.back()));
    std::vector<int> gaps;
    std::vector<SlotHeights> heights;
    for (std::size_t i = 0; i < docked.size(); ++i) {
        const ShelfWidget* widget = docked[i]->widget;
        const int edge = inset(*widget);
        const int padding = docked[i]->padding;
        const int inner = area.width() - 2 * edge;
        if (i > 0)
            gaps.push_back(gap(*docked[i - 1], *docked[i]));
        heights.push_back({ widget->heightForWidth(inner) + 2 * (edge + padding),
            widget->minimumHeightForWidth(inner) + 2 * (edge + padding), widget->wantsSpare() });
    }
    const std::vector<QRect> rects = layoutSlots(area, gaps, heights);
    QStringList cut;
    for (const std::size_t i : cutOffSlots(area, rects))
        cut.append(docked[i]->id);
    if (std::exchange(m_cutOff, cut) != cut)
        emit cutOffChanged();
    for (std::size_t i = 0; i < rects.size(); ++i) {
        const int edge = inset(*docked[i]->widget);
        const int padding = docked[i]->padding;
        docked[i]->rect = rects[i];
        docked[i]->widget->setGeometry(
            rects[i].adjusted(edge, edge + padding, -edge, -edge - padding));
    }
    update();
}

// A slot for `id`, holding a new widget unless the widget cannot run here.
Panel::Slot Panel::make(const QString& id)
{
    Slot slot;
    slot.id = id;
    if (m_config.typeOf(id) != u"separator"_s)
        slot.padding = m_config.padding(id);
    slot.widget = m_create(id, this);
    if (slot.widget) {
        connect(slot.widget, &ShelfWidget::heightChanged, this, &Panel::relayout);
        slot.widget->setSide(m_side);
        slot.widget->setWorkspaceFont(m_workspaceFont);
        slot.widget->show();
    }
    return slot;
}

Panel::Slot* Panel::find(const QString& id)
{
    const auto slot = std::ranges::find(m_slots, id, &Slot::id);
    return slot == m_slots.end() ? nullptr : &*slot;
}

// The first time, the window opens beside the panel, level with the slot as far as the screen
// allows.
void Panel::lift(Slot& slot)
{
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
        [this, id](QPoint at, QPoint global) { showMenu(id, at, global); });
    // The place is the frame's, as pos() reads it back. Qt takes it so only for a window it has
    // yet to make; one made already goes by its inside, which fvwm put 11 pixels low.
    QPoint at = docked.topLeft();
    if (const auto remembered = m_windowPositions.find(id); remembered != m_windowPositions.end()) {
        at = remembered->second;
    } else {
        const QRect bounds = screen()->geometry();
        at.setX(m_side == Qt::LeftEdge ? geometry().right() + 1 + windowGap
                                       : geometry().left() - windowGap - window.width());
        at.setY(std::clamp(at.y(), bounds.top(), bounds.bottom() + 1 - window.height()));
    }
    window.move(at);
    window.show();
    relayout();
}

void Panel::dock(Slot& slot)
{
    m_windowPositions[slot.id] = slot.window->pos();
    slot.widget->setParent(this);
    slot.widget->show();
    slot.window.reset();
    relayout();
    emit arranged();
}

void Panel::put(const QString& id, const QString& before)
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

void Panel::remove(const QString& id)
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
