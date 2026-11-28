#pragma once

#include "panel/config.h"
#include "panel/dock.h"

#include <QTimer>
#include <QWidget>

#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

class Catalog;
class PopOut;
class ShelfWidget;
struct Palette;

constexpr int narrowestPanel = 110;
constexpr int widestPanel = 420;

// The top-level window down one side of the primary screen, holding a column of widgets. A
// widget can leave the column for a window of its own and come back to its place.
class Panel : public QWidget {
    Q_OBJECT

public:
    // Makes the item the config calls `id`, or gives null for one that cannot run here.
    using Create = std::function<ShelfWidget*(const QString& id, QWidget* parent)>;

    // `offered` names the widgets that can run here, which New Item offers. `catalog` gives the
    // names of their types, and `config` the names the user gave the items.
    Panel(const Palette& palette, const Catalog& catalog, const Config& config, QStringList offered,
        Create create);
    ~Panel() override;

    // Replaces the widgets with those `order` names, `poppedOut` of them in windows of their own.
    // A widget that cannot run here keeps its place in the order.
    void arrange(const QStringList& order, const QStringList& poppedOut);
    // Where each widget's window was last, by id. A widget that pops out goes back there.
    void setWindowPositions(const std::map<QString, QPoint>& positions);
    void setSide(Qt::Edge side);
    // Clamped between narrowestPanel and widestPanel.
    void setWidth(int width);
    // Pixels of face above and below each widget that wants spacing, around a rule between
    // widgets. None, and no rule, at 0.
    void setSpacing(int spacing);
    // Face above and below the docked item `id`. Its popped-out window ignores it.
    void setPadding(const QString& id, int padding);
    // Gives every widget, docked or in a window, `font` as the workspace's.
    void setWorkspaceFont(const paint::FontChoice& font);
    void paletteChanged();

    Qt::Edge side() const { return m_side; }
    const QStringList& offered() const { return m_offered; }
    // Makes the widgets that could not run, which a newly offered type may now let run.
    void setOffered(QStringList offered);
    // The types New Item lists: those that fit the shelf and are offered, leaving out single ones
    // that are placed.
    QStringList fitting() const;
    const Catalog& catalog() const { return m_catalog; }
    // What the user calls the widget `id`: its name in the config, or else its type's.
    QString name(QStringView id) const;
    QStringList order() const;
    QStringList poppedOut() const;
    // The docked widgets, in order, that the layout runs past the end of the panel.
    const QStringList& cutOff() const { return m_cutOff; }
    const std::map<QString, QPoint>& windowPositions() const { return m_windowPositions; }
    // The widget `id` docked or in a window, or null if it is not placed or cannot run here.
    ShelfWidget* widget(const QString& id) const;

    // Puts the widget `id` in front of `before`, or last when `before` is empty, making it if it
    // is not placed.
    void put(const QString& id, const QString& before);
    // Takes the widget `id` off the panel, whether or not it can run here.
    void remove(const QString& id);
    // Moves the widget `id` into a window of its own.
    void popOut(const QString& id);
    // Brings the widget `id` back from its window to its place.
    void dock(const QString& id);
    // The config has a new name for the widget `id`: its window, if it has one, takes it as its
    // title.
    void retitle(const QString& id);

signals:
    // Changes made on the panel itself, not through the setters.
    void widthDragged(int width);
    // A widget was put or removed, popped out or came back, or a window holding one settled
    // somewhere new.
    void arranged();
    // A widget was made or deleted.
    void widgetsChanged();
    // The widgets that the layout runs past the end changed.
    void cutOffChanged();
    // A widget took its new name.
    void renamed(const QString& id);
    void paddingChanged();
    // `id` is the widget whose menu asked, empty for the shelf's.
    void settingsRequested(const QString& id);
    void quitRequested();

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void contextMenuEvent(QContextMenuEvent* event) override;

private:
    struct Slot {
        QString id;
        ShelfWidget* widget = nullptr;
        // Holds the widget while it is out of the panel.
        std::unique_ptr<PopOut> window;
        // Where the widget is while it is docked.
        QRect rect;
        int padding = 0;

        bool docked() const { return widget && !window; }
    };
    struct Drag {
        int fromX = 0;
        int width = 0;
    };

    QRect frameRect() const;
    QRect slotArea() const;
    void place(int width);
    // The face a docked slot keeps above and below it.
    int room(const Slot& slot) const;
    // The face between the docked slots `above` and `below`: the rule and the room beside it, or
    // nothing when there is no spacing.
    int gap(const Slot& above, const Slot& below) const;
    // The top row of the rule under `above`.
    int ruleTop(const Slot& above) const;
    void relayout();
    Slot make(const QString& id);
    Slot* find(const QString& id);
    void lift(Slot& slot);
    void dock(Slot& slot);
    // Pops up the menu for a right click at `at` in the widget `id`, or the shelf's if `id` is
    // empty, at `global` on the screen.
    void showMenu(const QString& id, QPoint at, QPoint global);

    const Palette& m_palette;
    const Catalog& m_catalog;
    const Config& m_config;
    QStringList m_offered;
    Create m_create;
    Qt::Edge m_side = Qt::RightEdge;
    int m_spacing = 0;
    paint::FontChoice m_workspaceFont = paint::textChoice();
    std::vector<Slot> m_slots;
    QStringList m_cutOff;
    std::map<QString, QPoint> m_windowPositions;
    // Carries the resize cursor over the frame, where a cursor on the panel would leak into
    // the widgets.
    QWidget m_grip { this };
    std::optional<Drag> m_drag;
    DockHints m_dock;
    QTimer m_settle;
};
