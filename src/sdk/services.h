#pragma once

#include <memory>

class Mpris;
class Pulse;
class WindowModel;
class XWindowModel;

// What the program runs once for every item: each is made when first asked for and shared by
// every item that asks.
class Services {
public:
    // None at all, for rendering and testing.
    Services();
    // `windows` is null on a desktop that lists none.
    explicit Services(WindowModel* windows);
    ~Services();

    // Whether the items are on a desktop, and so can lack something there.
    bool live() const { return m_live; }
    WindowModel* windows() const { return m_windows; }
    // The same window list where it is X's, else null.
    XWindowModel* xWindows() const;
    // Null if the service cannot be had here.
    Pulse* pulse();
    Mpris* mpris();

private:
    bool m_live = false;
    WindowModel* m_windows = nullptr;
    std::unique_ptr<Pulse> m_pulse;
    std::unique_ptr<Mpris> m_mpris;
};
