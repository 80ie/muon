#pragma once

#include "panel/config.h"
#include "panel/lineup.h"
#include "wayland/layerdock.h"
#include "x11/dockhints.h"

#include <QMargins>
#include <QTimer>
#include <QVariantAnimation>
#include <QWidget>

#include <array>
#include <map>
#include <optional>

class Catalog;
class ShelfWidget;
struct Palette;

// The top-level window along one edge of the primary screen, holding a column of widgets, or a
// row on the top or bottom. A widget can leave it for a window of its own and come back to its
// place. The calls that name an item reach it in a group too.
class Panel : public QWidget {
    Q_OBJECT

public:
    // `catalog` gives the names of the widgets' types, and `config` the names the user gave the
    // items. The panel keeps `config.windowPositions` up to date.
    Panel(const Palette& palette, const Catalog& catalog, Config& config, Lineup::Create create);

    // Replaces the widgets with those `order` names, `poppedOut` of them in windows of their own.
    // A widget that cannot run here keeps its place in the order.
    void arrange(const QStringList& order, const QStringList& poppedOut);
    void setSide(Qt::Edge side);
    // How thick it is while open, clamped to the edge's thicknessLimits.
    void setThickness(int thickness);
    // Closed, the shelf is its ridge alone and keeps its thickness for when it opens.
    void setOpen(bool open);
    // Closes it, and has it slide out over the windows while the pointer is on it, taking no more
    // room; or opens it for good.
    void setAutoHide(bool on);
    // Opens it, or closes it the way it was closed before.
    void toggle() { setOpen(!isOpen()); }
    // How thick the shelf on each edge of the screen is, 0 where there is none, and which of them
    // have the corners. This panel's own thickness is not read. No shelves until this is called.
    void setShelves(const QMargins& shelves, Qt::Orientation corners);
    // Whether a drag of the ridge goes by standardThickness(). Any drag can close the shelf.
    void setStandardIncrements(bool on) { m_standardIncrements = on; }
    // Pixels of face above and below each widget that wants spacing, around a rule between
    // widgets. None, and no rule, at 0.
    void setSpacing(int spacing);
    // Face above and below the docked item `id`. Its popped-out window ignores it.
    void setPadding(const QString& id, int padding);
    // A titlebar above the docked item `id`, which can collapse the item to it.
    void setTitlebar(const QString& id, bool on);
    void setCollapsed(const QString& id, bool collapsed);
    // Gives every widget, docked or in a window, `font` as the workspace's.
    void setWorkspaceFont(const paint::FontChoice& font);
    void paletteChanged();

    Qt::Edge side() const { return m_side; }
    bool isOpen() const { return m_state == State::Open; }
    // Whether it comes out for the pointer. One that the user has since opened does not.
    bool autoHides() const { return m_autoHide && !isOpen(); }
    int openThickness() const { return m_thickness; }
    // The room it takes: closedThickness while it is closed, out over the windows or not.
    int thickness() const;
    // Makes the widgets that could not run before.
    void makeMissing();
    const Catalog& catalog() const { return m_catalog; }
    // What the user calls the widget `id`: its name in the config, or else its type's.
    QString name(QStringView id) const;
    // The shelf's own items, in order.
    QStringList order() const;
    // Every item placed, in order, each group's items after it.
    QStringList keys() const;
    // The items in windows of their own, in the order of keys().
    QStringList poppedOut() const;
    // Each group placed, by key, with its items in order.
    std::map<QString, QStringList> groups() const { return m_lineup.groups(); }
    // The docked widgets, in order, that the layout runs past the end of the panel.
    const QStringList& cutOff() const { return m_lineup.cutOff(); }
    // The widget `id` docked or in a window, or null if it is not placed or cannot run here.
    ShelfWidget* widget(const QString& id) const;

    // Puts the widget `id` in front of `before`, or last when `before` is empty, making it if it
    // is not placed. A new widget goes into the group that holds `before`; a placed one moves
    // within the column that holds it.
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
    // The user let go of the ridge with the shelf at `thickness`, or closed, to open to it.
    void thicknessDragged(int thickness);
    // thickness() is another, by a drag as it goes or by a setter.
    void thicknessChanged();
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
    // A click on the titlebar of the item `id` collapsed it or opened it.
    void collapsedChanged(const QString& id, bool collapsed);
    // `id` is the widget whose menu asked, empty for the shelf's.
    void settingsRequested(const QString& id);
    void quitRequested();

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void enterEvent(QEnterEvent* event) override;
    void leaveEvent(QEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void contextMenuEvent(QContextMenuEvent* event) override;

private:
    // Out is a closed shelf that the pointer has brought out over the windows.
    enum class State { Closed, Out, Open };

    // A press on the ridge, a click until it has moved. The rest is as the press found it.
    struct Drag {
        QPoint from;
        State state = State::Closed;
        int extent = 0;
        int thickness = 0;
        bool moved = false;
    };

    // A shelf at one end of this one, 0 thick where there is none.
    struct Neighbor {
        Qt::Edge edge;
        int thickness;
    };

    std::array<Neighbor, 2> neighbors() const;
    bool hasCorners() const { return orientation(m_side) == m_corners; }
    QRect frameRect() const;
    void become(State state, int thickness);
    // Takes a closed shelf out over the windows, or back.
    void slide(State to);
    // Whether the pointer has business with the shelf, though Qt says it has left: a menu or a
    // drag, or another program's window on it.
    bool held() const;
    void place();
    void placeChildren();
    // Pops up the menu for a right click at `at` in the widget `id`, or the shelf's if `id` is
    // empty, at `global` on the screen.
    void showMenu(const QString& id, QPoint at, QPoint global);

    const Palette& m_palette;
    const Catalog& m_catalog;
    Qt::Edge m_side = Qt::RightEdge;
    int m_thickness = 160;
    State m_state = State::Open;
    // How thick it is on the screen, on its way between its ridge's and its own.
    int m_extent = 160;
    bool m_autoHide = false;
    bool m_standardIncrements = true;
    QMargins m_shelves;
    Qt::Orientation m_corners = Qt::Horizontal;
    // Carries the resize cursor over the frame, where a cursor on the panel would leak into
    // the widgets.
    QWidget m_grip { this };
    Lineup m_lineup;
    std::optional<Drag> m_drag;
    DockHints m_dock;
    LayerDock m_layer;
    QTimer m_settle;
    QTimer m_leave;
    QVariantAnimation m_slide;
};
