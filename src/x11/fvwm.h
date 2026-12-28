#pragma once

#include <QByteArray>
#include <QObject>
#include <QProcess>
#include <QStringList>

// Whether fvwm takes commands here: FvwmMFL's socket is there and FvwmCommand is installed.
bool fvwmReachable();

// Commands to fvwm through FvwmCommand, which fvwm takes in the order they were sent.
class FvwmCommands : public QObject {
    Q_OBJECT

public:
    FvwmCommands();
    ~FvwmCommands() override;

    void send(const QStringList& commands);

signals:
    void failed(const QByteArray& why);

private:
    void flush();

    QProcess m_process;
    QStringList m_queued;
};
