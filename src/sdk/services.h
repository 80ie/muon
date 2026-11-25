#pragma once

#include <memory>

class Mpris;
class Pulse;
class WindowModel;

// What the program runs once for every item: each is made when first asked for and shared by
// every item that asks. Without a window list, as when rendering or testing, there are none.
class Services {
public:
    explicit Services(WindowModel* windows);
    ~Services();

    // Null without X.
    WindowModel* windows() const { return m_windows; }
    // Null if the service cannot be had here.
    Pulse* pulse();
    Mpris* mpris();

private:
    WindowModel* m_windows;
    std::unique_ptr<Pulse> m_pulse;
    std::unique_ptr<Mpris> m_mpris;
};
