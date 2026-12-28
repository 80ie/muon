#include "paint/side.h"
#include "wayland/layerdock.h"

#include <QApplication>
#include <QDir>
#include <QProcess>
#include <QScreen>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>
#include <QWidget>

using namespace Qt::StringLiterals;

class LayerDockTest : public QObject {
    Q_OBJECT

private slots:
    void aNewThicknessKeepsNewRoom()
    {
        QWidget panel(nullptr, Qt::FramelessWindowHint);
        LayerDock dock(panel);
        QScreen* screen = QGuiApplication::primaryScreen();
        const auto place = [&](int thickness, int room) {
            dock.place(
                Qt::RightEdge, strip(screen->geometry(), Qt::RightEdge, thickness), room, screen);
        };
        place(160, 160);
        panel.show();
        QWidget window(nullptr, Qt::FramelessWindowHint);
        window.showMaximized();
        QTRY_COMPARE(window.width(), screen->geometry().width() - 160);

        place(6, 6);
        QTRY_COMPARE(window.width(), screen->geometry().width() - 6);
        place(200, 200);
        QTRY_COMPARE(window.width(), screen->geometry().width() - 200);
        // Out over the windows, it takes no more than its ridge.
        place(200, 6);
        QTRY_COMPARE(window.width(), screen->geometry().width() - 6);
    }
};

// Runs in a labwc of its own, without a screen, in a runtime directory of its own.
int main(int argc, char** argv)
{
    const QString labwc = QStandardPaths::findExecutable(u"labwc"_s);
    if (labwc.isEmpty()) {
        qInfo("no labwc to run in");
        return 77;
    }
    const QTemporaryDir runtime;
    qputenv("XDG_RUNTIME_DIR", runtime.path().toUtf8());
    qputenv("WLR_BACKENDS", "headless");
    qputenv("WLR_RENDERER", "pixman");
    qputenv("WLR_LIBINPUT_NO_DEVICES", "1");
    QProcess compositor;
    compositor.setProcessChannelMode(QProcess::ForwardedErrorChannel);
    compositor.start(labwc, { u"-C"_s, runtime.path() });
    const auto sockets
        = [&] { return QDir(runtime.path()).entryList({ u"wayland-?"_s }, QDir::System); };
    if (!QTest::qWaitFor([&] { return !sockets().isEmpty(); })) {
        qWarning("labwc does not start");
        return 1;
    }
    qputenv("WAYLAND_DISPLAY", sockets().constFirst().toUtf8());
    qputenv("QT_QPA_PLATFORM", "wayland");

    int failed = 0;
    {
        QApplication app(argc, argv);
        LayerDockTest test;
        failed = QTest::qExec(&test, argc, argv);
    }
    compositor.terminate();
    compositor.waitForFinished();
    return failed;
}

#include "layerdock_test.moc"
