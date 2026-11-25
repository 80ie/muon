#include "sdk/services.h"
#include "media/mpris.h"
#include "media/pulse.h"

#include <QDBusConnection>

Services::Services(WindowModel* windows)
    : m_windows(windows)
{
}

Services::~Services() = default;

Pulse* Services::pulse()
{
    if (m_windows && !m_pulse)
        m_pulse = std::make_unique<Pulse>(nullptr);
    return m_pulse.get();
}

Mpris* Services::mpris()
{
    if (m_windows && !m_mpris) {
        if (const QDBusConnection bus = QDBusConnection::sessionBus(); bus.isConnected())
            m_mpris = std::make_unique<Mpris>(bus, nullptr);
        else
            qWarning("mpris: no session bus");
    }
    return m_mpris.get();
}
