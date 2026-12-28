#pragma once

#include <QDBusConnection>
#include <QFile>
#include <QProcess>
#include <QTemporaryDir>

// A session bus of the test's own, with no service activation, listening only inside a directory
// of its own. Nothing in a test may reach the user's session bus, where real programs run.
class TestBus {
public:
    ~TestBus()
    {
        m_daemon.kill();
        m_daemon.waitForFinished();
    }

    // False if there is no dbus-daemon to run.
    bool start()
    {
        QFile config(m_dir.filePath(QStringLiteral("bus.conf")));
        if (!m_dir.isValid() || !config.open(QIODevice::WriteOnly))
            return false;
        config.write(QStringLiteral(R"(<busconfig>
  <type>session</type>
  <listen>unix:dir=%1</listen>
  <auth>EXTERNAL</auth>
  <policy context="default">
    <allow send_destination="*" eavesdrop="true"/>
    <allow eavesdrop="true"/>
    <allow own="*"/>
  </policy>
</busconfig>
)")
                .arg(m_dir.path())
                .toUtf8());
        config.close();
        m_daemon.start(QStringLiteral("dbus-daemon"),
            { QStringLiteral("--config-file=") + config.fileName(), QStringLiteral("--nofork"),
                QStringLiteral("--print-address") });
        if (!m_daemon.waitForReadyRead(5000))
            return false;
        m_address = QString::fromUtf8(m_daemon.readLine()).trimmed();
        qputenv("DBUS_SESSION_BUS_ADDRESS", m_address.toUtf8());
        return m_address.startsWith(QStringLiteral("unix:path=") + m_dir.path());
    }

    // A new one each time.
    QDBusConnection connection()
    {
        return QDBusConnection::connectToBus(
            m_address, QStringLiteral("test%1").arg(++m_connections));
    }

private:
    QTemporaryDir m_dir;
    QProcess m_daemon;
    QString m_address;
    int m_connections = 0;
};
