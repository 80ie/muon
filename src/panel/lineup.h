#pragma once

#include "paint/font.h"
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

// Items in slots down a column, each widget in a raised box unless it asks for none, with the
// shelf's spacing and a rule between slots. An item can leave its slot for a window of its own
// and come back to it. A group in a slot holds a lineup of its own, which the calls that name an
// item reach through holder().
class Lineup : public QWidget {
    Q_OBJECT

public:
    // Makes the item the config calls `id`, or gives null for one that cannot run here.
    using Create = std::function<ShelfWidget*(const QString& id, QWidget* parent)>;

    // Keeps `windowPositions` up to date: where each item's window was last, by id.
    Lineup(const Palette& palette, const Catalog& catalog, const Config& config, Create create,
        std::map<QString, QPoint>& windowPositions, QWidget* parent);
    ~Lineup() override;

    void arrange(const QStringList& order, const QStringList& poppedOut);
    void setSide(Qt::Edge side);
    void setSpacing(int spacing);
    void setPadding(const QString& id, int padding);
    // A titlebar above the item `id`'s box, with the item hidden while `collapsed`. Turning the
    // titlebar off opens the item. A window never has one.
    void setTitlebar(const QString& id, bool on);
    void setCollapsed(const QString& id, bool collapsed);
    void setWorkspaceFont(const paint::FontChoice& font);
    void paletteChanged();
    void paletteSettled();
    // Makes the widgets that could not run before, in groups too.
    void makeMissing();

    // The column at `width`: the docked slots, the face between them and the room at its ends.
    int heightForWidth(int width) const override;
    int minimumHeightForWidth(int width) const;
    // A docked item that shows takes a share of spare height.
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
    // The column's natural height may have changed.
    void heightChanged();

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
        // Where the widget is while it is docked.
        QRect rect;
        int padding = 0;
        bool titlebar = false;
        bool collapsed = false;

        bool docked() const { return widget && !window; }
        // Shows its titlebar alone.
        bool shut() const { return docked() && collapsed; }
        int titleHeight() const;
        QRect titleRect() const { return { rect.topLeft(), QSize(rect.width(), titleHeight()) }; }
        // What the docked slot asks for in a column `width` wide.
        SlotHeights heights(int width) const;
    };

    struct Column {
        // The indices of the docked slots, top to bottom.
        std::vector<std::size_t> docked;
        std::vector<int> gaps;
        std::vector<SlotHeights> heights;
        // The room above the first docked slot and below the last.
        int top = 0;
        int bottom = 0;
        int natural = 0;
        int minimum = 0;
    };

    // The face a docked slot keeps above and below it.
    int room(const Slot& slot) const;
    // The face between the docked slots `above` and `below`: the rule and the room beside it, or
    // nothing when there is no spacing.
    int gap(const Slot& above, const Slot& below) const;
    // The top row of the rule under `above`.
    int ruleTop(const Slot& above) const;
    Column column(int width) const;
    void relayout();
    void place(Slot& slot, const QRect& r);
    // Lays the slots out again after a change to the column, which a group's slot outside follows.
    void reflow();
    Slot make(const QString& id);
    ShelfWidget* makeGroup(const QString& id);
    Slot* find(const QString& id);
    const Lineup* holding(const QString& id) const;
    void lift(Slot& slot);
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
    // The spacing above the first slot and below the last is the shelf's, which a group's lineup
    // leaves to the group's slot outside.
    bool m_endRoom = true;
    paint::FontChoice m_workspaceFont = paint::textChoice();
    std::vector<Slot> m_slots;
    QStringList m_cutOff;
};
