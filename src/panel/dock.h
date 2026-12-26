#pragma once

#include <QMargins>
#include <QRect>
#include <qwindowdefs.h>

#include <array>

struct xcb_connection_t;

// The part of `screen` that the shelf on `edge` lies along its edge of, where `shelves` is how
// thick the shelf on each edge is. One that lies as `corners` has it all, and any other stands
// between those, over the ridges of the open ones.
QRect shelfRoom(
    Qt::Edge edge, const QRect& screen, const QMargins& shelves, Qt::Orientation corners);

// _NET_WM_STRUT_PARTIAL for a panel at `panel` docked to `side` of the root window `root`, both in
// the screen's pixels: the reservation along the left, right, top and bottom, then where each
// starts and ends.
std::array<quint32, 12> strutPartial(Qt::Edge side, const QRect& panel, const QRect& root);

// The X properties that make a window a panel: the dock window type and the strut. Without an
// X connection they do nothing.
class DockHints {
public:
    explicit DockHints(WId window);
    void setStrut(Qt::Edge side, const QRect& panel, const QRect& root) const;

private:
    xcb_connection_t* m_connection = nullptr;
    quint32 m_window = 0;
    quint32 m_strut = 0;
    quint32 m_strutPartial = 0;
};
