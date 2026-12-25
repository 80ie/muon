#pragma once

#include "paint/font.h"
#include "paint/side.h"
#include "panel/layout.h"

#include <QWidget>

#include <functional>
#include <map>
#include <memory>
#include <vector>

class Catalog;
class PopOut;
class ShelfWidget;
struct Config;
struct Palette;

// Items in slots down a column, or along a row on a top or bottom shelf, each widget in a raised
// box unless it asks for none, with the shelf's spacing and a rule between slots. An item can leave
// its slot for a window of its own and come back to it. A group in a slot holds a lineup of its
// own, which the calls that name an item reach through holder().
class Lineup : public QWidget {
    Q_OBJECT

public:
    // Makes the item the config calls `id`, or gives null for one that cannot run here. An item
    // whose type does not fit the side is not asked for, and has no widget either.
    using Create = std::function<ShelfWidget*(const QString& id, QWidget* parent)>;

    // Keeps `windowPositions` up to date: where each item's window was last, by id.
    Lineup(const Palette& palette, const Catalog& catalog, const Config& config, Create create,
        std::map<QString, QPoint>& windowPositions, QWidget* parent);
    ~Lineup() override;

    void arrange(const QStringList& order, const QStringList& poppedOut);
    // A turn between column and row removes the widgets that no longer fit and makes those that
    // do again.
    void setSide(Qt::Edge side);
    void setSpacing(int spacing);
    void setPadding(const QString& id, int padding);
    // A titlebar above the item `id`'s box, or left of it in a row, with the item hidden while
    // `collapsed`. Turning the titlebar off opens the item. A window never has one.
    void setTitlebar(const QString& id, bool on);
    void setCollapsed(const QString& id, bool collapsed);
    void setWorkspaceFont(const paint::FontChoice& font);
    void paletteChanged();
    void paletteSettled();
    // Makes the widgets that could not run before, in groups too.
    void makeMissing();

    // The length of the column or row `thickness` thick: the docked slots, the face between them
    // and the room at its ends.
    int naturalLength(int thickness) const;
    int minimumLength(int thickness) const;
    // A docked item that shows takes a share of spare length.
    bool wantsSpare() const;

    QString name(QStringView id) const;
    QStringList order() const;
    // Every item placed, in order, each group's items after it.
    QStringList keys() const;
    // The items in windows of their own, in the order of keys().
    QStringList poppedOut() const;
    // Each group placed, by key, with its items in order.
    std::map<QString, QStringList> groups() const;
    const QStringList& cutOff() const { return m_cutOff; }
    ShelfWidget* widget(const QString& id) const;
    // The lineup that holds the item `id`: this one, or one in a group in it at any depth. This
    // one where none does.
    Lineup& holder(const QString& id);
    const Lineup& holder(const QString& id) const;

    void put(const QString& id, const QString& before);
    void remove(const QString& id);
    void popOut(const QString& id);
    void dock(const QString& id);
    void retitle(const QString& id);

signals:
    void arranged();
    void widgetsChanged();
    void cutOffChanged();
    void paddingChanged();
    // A click on the titlebar of the item `id` collapsed it or opened it.
    void collapsedChanged(const QString& id, bool collapsed);
    // A right click on the item `id`: `at` in its widget's coordinates, `global` on the screen.
    void menuRequested(const QString& id, QPoint at, QPoint global);
    // The natural length may have changed.
    void lengthChanged();

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void contextMenuEvent(QContextMenuEvent* event) override;

private:
    struct Slot {
        QString id;
        ShelfWidget* widget = nullptr;
        // Holds the widget while it is out of its slot.
        std::unique_ptr<PopOut> window;
        // Where the widget is while it is docked, as if in a column.
        QRect rect;
        int padding = 0;
        bool titlebar = false;
        bool collapsed = false;

        bool docked() const { return widget && !window; }
        // Shows its titlebar alone.
        bool shut() const { return docked() && collapsed; }
    };

    struct Line {
        // The indices of the docked slots, from the start.
        std::vector<std::size_t> docked;
        std::vector<int> gaps;
        std::vector<SlotLengths> lengths;
        // The room before the first docked slot and after the last.
        int start = 0;
        int end = 0;
        int natural = 0;
        int minimum = 0;
    };

    // Between the lineup's coordinates and a column's, either way.
    QRect turned(const QRect& r) const { return isHorizontal(m_side) ? transposed(r) : r; }
    // The side the widget of a window is on, which keeps it a column.
    Qt::Edge windowSide() const { return isHorizontal(m_side) ? Qt::RightEdge : m_side; }
    QFont titleFont() const;
    // The titlebar's length along the shelf, 0 without one.
    int titleLength(const Slot& slot) const;
    QRect titleRect(const Slot& slot) const
    {
        return { slot.rect.topLeft(), QSize(slot.rect.width(), titleLength(slot)) };
    }
    // What `widget` asks for along the shelf, `thickness` thick.
    SlotLengths asked(const ShelfWidget& widget, int thickness) const;
    // What the docked slot asks for.
    SlotLengths lengths(const Slot& slot, int thickness) const;
    // The face a docked slot keeps before and after it.
    int room(const Slot& slot) const;
    // The face between the docked slots `above` and `below`: the rule and the room beside it, or
    // nothing when there is no spacing.
    int gap(const Slot& above, const Slot& below) const;
    // Where the rule after `above` starts.
    int ruleStart(const Slot& above) const;
    Line line(int thickness) const;
    void relayout();
    void place(Slot& slot, const QRect& r);
    // Removes the widgets whose types do not fit the side, and their windows.
    void dropUnfit();
    // Lays the slots out again after a change to them, which a group's slot outside follows.
    void reflow();
    Slot make(const QString& id);
    ShelfWidget* makeGroup(const QString& id);
    Slot* find(const QString& id);
    const Lineup* holding(const QString& id) const;
    void lift(Slot& slot);
    // Where a window of `size` first opens for the slot at `docked`, both on the screen.
    QPoint windowPlace(const QRect& docked, QSize size) const;
    // The screen on the desktop's side of the panel, clear of it.
    QRect desktopSide() const;
    // Lifts the docked items `ids` names, in groups too, each after its group has its place.
    void liftAll(const QStringList& ids);
    void dock(Slot& slot);

    const Palette& m_palette;
    const Catalog& m_catalog;
    const Config& m_config;
    Create m_create;
    std::map<QString, QPoint>& m_windowPositions;
    Qt::Edge m_side = Qt::RightEdge;
    int m_spacing = 0;
    // The spacing before the first slot and after the last is the shelf's, which a group's lineup
    // leaves to the group's slot outside.
    bool m_endRoom = true;
    paint::FontChoice m_workspaceFont = paint::textChoice();
    std::vector<Slot> m_slots;
    QStringList m_cutOff;
};
