// The calls of XWindowModel that ask the window manager for something.
#include "x11/connection.h"
#include "x11/xwindowmodel.h"

#include <QString>

#include <algorithm>
#include <array>

using namespace Qt::StringLiterals;

namespace {

// ICCCM 4.1.4, and the EWMH source indication of a pager.
constexpr quint32 iconicState = 3;
constexpr quint32 fromPager = 2;
constexpr quint32 removeState = 0;
constexpr quint32 addState = 1;

void send(const XConnection& x, quint32 window, xcb_atom_t type, std::array<quint32, 5> data)
{
    xcb_client_message_event_t message { };
    message.response_type = XCB_CLIENT_MESSAGE;
    message.format = 32;
    message.window = window;
    message.type = type;
    std::ranges::copy(data, message.data.data32);
    xcb_send_event(x.xcb(), false, x.screen().root,
        XCB_EVENT_MASK_SUBSTRUCTURE_NOTIFY | XCB_EVENT_MASK_SUBSTRUCTURE_REDIRECT,
        reinterpret_cast<const char*>(&message));
    xcb_flush(x.xcb());
}

QString onWindow(quint32 window, const QString& command)
{
    return u"WindowId 0x%1 "_s.arg(window, 0, 16) + command;
}

} // namespace

void XWindowModel::activate(quint32 window)
{
    send(m_x, window, m_x.atoms().activeWindow, { fromPager, XCB_CURRENT_TIME, 0, 0, 0 });
}

void XWindowModel::minimize(quint32 window)
{
    send(m_x, window, m_x.atoms().wmChangeState, { iconicState, 0, 0, 0, 0 });
}

void XWindowModel::close(quint32 window)
{
    send(m_x, window, m_x.atoms().closeWindow, { XCB_CURRENT_TIME, fromPager, 0, 0, 0 });
}

void XWindowModel::setMaximized(quint32 window, bool maximized)
{
    const Atoms& atoms = m_x.atoms();
    send(m_x, window, atoms.wmState,
        { maximized ? addState : removeState, atoms.stateMaximizedVert, atoms.stateMaximizedHorz,
            fromPager, 0 });
}

void XWindowModel::setPinned(quint32 window, bool pinned)
{
    const Atoms& atoms = m_x.atoms();
    send(m_x, window, atoms.wmState,
        { pinned ? addState : removeState, atoms.stateSticky, 0, fromPager, 0 });
}

void XWindowModel::showPage(QPoint page)
{
    m_fvwm.send({ u"GotoPage %1 %2"_s.arg(page.x()).arg(page.y()) });
}

void XWindowModel::focus(quint32 window)
{
    m_fvwm.send({ onWindow(window, u"FlipFocus NoWarp"_s) });
}

// fvwm's Move keeps the window in the working area of the page it lands on, clear of the shelf.
void XWindowModel::moveBy(quint32 window, QPoint by)
{
    m_fvwm.send({ onWindow(window, QString::asprintf("Move w%+dp w%+dp", by.x(), by.y())),
        onWindow(window, u"Raise"_s) });
}

// The press gave muon the pointer, as an implicit grab, and fvwm's interactive move needs it. So
// FvwmPager calls XUngrabPointer before its Move Pointer.
void XWindowModel::carry(quint32 window)
{
    xcb_ungrab_pointer(m_x.xcb(), XCB_CURRENT_TIME);
    xcb_flush(m_x.xcb());
    m_fvwm.send({ onWindow(window, u"Raise"_s), onWindow(window, u"Move Pointer"_s) });
}
