#include "x11/fvwm.h"

#include <QStandardPaths>

using namespace Qt::StringLiterals;

// FvwmMFL hands fvwm FVWMMFL_SOCKET only after StartFunction has run, so a panel started there
// never has it. FvwmCommand finds the socket without it.
bool fvwmReachable()
{
    return qEnvironmentVariableIsSet("FVWM_IS_FVWM3")
        && !QStandardPaths::findExecutable(u"FvwmCommand"_s).isEmpty();
}

FvwmCommands::FvwmCommands()
{
    m_process.setProgram(u"FvwmCommand"_s);
    m_process.setArguments({ u"-c"_s });
    m_process.setProcessChannelMode(QProcess::MergedChannels);
    connect(&m_process, &QProcess::finished, this, [this](int code, QProcess::ExitStatus status) {
        const QByteArray output = "FvwmCommand failed: " + m_process.readAll().trimmed();
        if (status != QProcess::NormalExit || code != 0)
            emit failed(output);
        flush();
    });
}

// ~QProcess reports a process still running as finished, when the queue is already gone.
FvwmCommands::~FvwmCommands() { m_process.disconnect(this); }

void FvwmCommands::send(const QStringList& commands)
{
    m_queued.append(commands);
    if (m_process.state() == QProcess::NotRunning)
        flush();
}

// One FvwmCommand at a time, so that fvwm takes the commands in the order they were sent.
void FvwmCommands::flush()
{
    if (m_queued.isEmpty())
        return;
    m_process.start();
    m_process.write((m_queued.join(u'\n') + u'\n').toUtf8());
    m_process.closeWriteChannel();
    m_queued.clear();
}
