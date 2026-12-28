#pragma once

#include <QWidget>

#include <xcb/xcb.h>

class QWindow;
class XWindowModel;
struct Client;

// A window that belongs to another program, reparented into this widget and kept at its size and
// place until it dies. The pager and the tray hold theirs here; so can windows the panel did not
// launch.
class ForeignSlot : public QWidget {
    Q_OBJECT

public:
    ForeignSlot(XWindowModel& windows, QWidget* parent);

    // Embeds the next client to appear whose WM_CLASS instance is `instance`.
    void find(const QString& instance);
    // Embeds `window` in place of the one held.
    void embed(quint32 window);
    // The window held, or 0.
    quint32 window() const { return m_window; }
    // The window of the panel that holds the one held, or 0 until Qt has put it there.
    quint32 parentWindow() const { return m_parent; }

signals:
    void embedded();
    // The window held went into the window `parentWindow()`.
    void reparented();
    // The window held changed its size or place.
    void configured();
    // `window`, which the slot held, was destroyed or taken out of it.
    void lost(quint32 window);

protected:
    void resizeEvent(QResizeEvent* event) override;

private:
    void offer(const Client& client);
    void handle(const xcb_generic_event_t* event);
    void release();

    XWindowModel& m_windows;
    QString m_wanted;
    quint32 m_window = 0;
    quint32 m_parent = 0;
    QWindow* m_foreign = nullptr;
    QWidget* m_container = nullptr;
};
