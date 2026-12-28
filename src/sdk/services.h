#pragma once

#include <memory>

class Mpris;
class Pulse;
class WindowModel;
class XWindowModel;

// What the program runs once for every item: each is made when first asked for and shared by
// every item that asks. Without a window list, as when rendering or testing, there are none.
class Services {
public:
    explicit Services(WindowModel* windows);
    ~Services();

    WindowModel* windows() const { return m_windows; }
    // The same window list where it is X's, else null.
    XWindowModel* xWindows() const;
    // Null if the service cannot be had here.
    Pulse* pulse();
    Mpris* mpris();

private:
    WindowModel* m_windows;
    std::unique_ptr<Pulse> m_pulse;
    std::unique_ptr<Mpris> m_mpris;
};
