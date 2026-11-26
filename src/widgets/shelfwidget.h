#pragma once

#include "paint/font.h"

#include <QWidget>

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
    // The natural height.
    int heightForWidth(int width) const override = 0;
    virtual int minimumHeightForWidth(int width) const { return heightForWidth(width); }
    // Takes a share of the height the panel has left over.
    virtual bool wantsSpare() const { return false; }
    // The panel draws a raised box round it and insets the widget by the box. Without, the widget
    // is the whole slot.
    virtual bool wantsBox() const { return true; }
    // Keeps the panel's spacing between itself and the rules and edges beside it.
    virtual bool wantsSpacing() const { return true; }
    // The side of the screen the shelf is on, when the widget is put on it and when the shelf
    // changes sides.
    virtual void setSide(Qt::Edge) { }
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
    void heightChanged();
};
