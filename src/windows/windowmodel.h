#pragma once

#include "windows/client.h"
#include "windows/pages.h"

#include <QObject>

#include <vector>

// The windows and the pages of the desktop, as its window manager or compositor gives them.
class WindowModel : public QObject {
    Q_OBJECT

public:
    // Every window the desktop lists.
    virtual const std::vector<Client>& clients() const = 0;
    // The windows a task list shows, in the order the desktop lists them.
    virtual const std::vector<Client>& shown() const = 0;
    // The pages, the viewport and the windows on the desk in view.
    virtual const World& world() const = 0;

    // What a click on its task does: minimizes the window if it is focused and on top, and
    // otherwise brings it forward.
    virtual void toggle(quint32 window) = 0;
    virtual void activate(quint32 window) = 0;
    virtual void minimize(quint32 window) = 0;
    virtual void close(quint32 window) = 0;
    virtual void setMaximized(quint32 window, bool maximized) = 0;
    virtual void setPinned(quint32 window, bool pinned) = 0;

    // What World View asks for. `page` is a column and a row.
    virtual void showPage(QPoint page) = 0;
    virtual void focus(quint32 window) = 0;
    // Moves the window by `by` in the desktop's coordinates, and raises it.
    virtual void moveBy(quint32 window, QPoint by) = 0;
    // Raises the window and has it follow the pointer, whose button is down on the panel.
    virtual void carry(quint32 window) = 0;

signals:
    // Once for a burst of events that changed shown().
    void changed();
    // Once for a burst of events that changed world().
    void worldChanged();
};
