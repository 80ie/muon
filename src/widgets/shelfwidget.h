#pragma once

#include "paint/font.h"

#include <QWidget>

#include <utility>

class QMenu;

// What the panel asks of the widget in each slot. A widget paints only its own rectangle and
// does not know whether it is docked.
class ShelfWidget : public QWidget {
    Q_OBJECT

public:
    explicit ShelfWidget(QWidget* parent)
        : QWidget(parent)
    {
        setFont(paint::textFont());
    }

    // The item type's id, stable across versions: config.toml names a type by it.
    virtual QString id() const = 0;
    // The natural height, in a column or a window of its own.
    int heightForWidth(int width) const override = 0;
    virtual int minimumHeightForWidth(int width) const { return heightForWidth(width); }
    // The natural width on a shelf along the top or the bottom, which only an item whose type
    // fits "horizontal" is asked for.
    virtual int widthForHeight(int height) const { return height; }
    virtual int minimumWidthForHeight(int height) const { return widthForHeight(height); }
    // Takes a share of the length the shelf has left over.
    virtual bool wantsSpare() const { return false; }
    // The panel draws a raised box round it and insets the widget by the box. Without, the widget
    // is the whole slot.
    virtual bool wantsBox() const { return true; }
    // Keeps the panel's spacing between itself and the rules and edges beside it.
    virtual bool wantsSpacing() const { return true; }
    // The side of the screen the shelf is on, which the panel gives the widget when it is put on
    // it and when the shelf changes sides.
    Qt::Edge side() const { return m_side; }
    void setSide(Qt::Edge side)
    {
        if (std::exchange(m_side, side) == side)
            return;
        emit sideChanged(side);
        update();
    }
    // The workspace's font, which the panel gives the widget when it is made and when it changes.
    // An item's font takes from it each part it leaves unset.
    const paint::FontChoice& workspaceFont() const { return m_workspaceFont; }
    void setWorkspaceFont(const paint::FontChoice& font)
    {
        if (std::exchange(m_workspaceFont, font) != font)
            emit workspaceFontChanged(font);
    }
    virtual void paletteChanged() { update(); }
    // Where a widget hands colors to another program, which would fall behind a drag in the editor.
    virtual void paletteSettled() { }
    // A page for the settings window that changes this widget's settings, or null if it has none.
    // The caller owns it.
    virtual QWidget* settingsPage() { return nullptr; }
    // Adds the widget's own entries to the menu the panel builds for a right click at `at`, in
    // this widget's coordinates.
    virtual void addMenuEntries(QMenu&, QPoint) { }

signals:
    void lengthChanged();
    void sideChanged(Qt::Edge side);
    void workspaceFontChanged(const paint::FontChoice& font);

private:
    Qt::Edge m_side = Qt::RightEdge;
    paint::FontChoice m_workspaceFont = paint::textChoice();
};
