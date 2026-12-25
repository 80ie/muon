#include "panel/dock.h"

#include <QTest>

using Strut = std::array<quint32, 12>;

class DockTest : public QObject {
    Q_OBJECT

private slots:
    void strutPartialValues()
    {
        const QRect screen(0, 0, 1600, 900);
        QCOMPARE(strutPartial(Qt::RightEdge, QRect(1440, 0, 160, 900), screen),
            (Strut { 0, 160, 0, 0, 0, 0, 0, 899, 0, 0, 0, 0 }));
        QCOMPARE(strutPartial(Qt::LeftEdge, QRect(0, 0, 160, 900), screen),
            (Strut { 160, 0, 0, 0, 0, 899, 0, 0, 0, 0, 0, 0 }));
    }

    void strutPartialOnTheTopAndBottom()
    {
        const QRect screen(0, 0, 1600, 900);
        QCOMPARE(strutPartial(Qt::TopEdge, QRect(160, 0, 1280, 32), screen),
            (Strut { 0, 0, 32, 0, 0, 0, 0, 0, 160, 1439, 0, 0 }));
        QCOMPARE(strutPartial(Qt::BottomEdge, QRect(160, 842, 1280, 58), screen),
            (Strut { 0, 0, 0, 58, 0, 0, 0, 0, 0, 0, 160, 1439 }));
    }

    // A panel along the bottom of the upper of two monitors reserves the whole of the lower one.
    void strutPartialAboveAnotherMonitor()
    {
        QCOMPARE(strutPartial(Qt::BottomEdge, QRect(0, 1022, 1920, 58), QRect(0, 0, 1920, 2160)),
            (Strut { 0, 0, 0, 1138, 0, 0, 0, 0, 0, 0, 0, 1919 }));
    }

    void topAndBottomShelvesLieBetweenTheSides()
    {
        const QRect screen(1920, 0, 1600, 900);
        QCOMPARE(shelfRoom(Qt::LeftEdge, screen, 160, 124), screen);
        QCOMPARE(shelfRoom(Qt::RightEdge, screen, 160, 124), screen);
        QCOMPARE(shelfRoom(Qt::TopEdge, screen, 160, 124), QRect(2080, 0, 1316, 900));
        QCOMPARE(shelfRoom(Qt::BottomEdge, screen, 0, 124), QRect(1920, 0, 1476, 900));
    }

    // A strut is measured from the edge of the root window, so a panel on the right of the left
    // of two monitors reserves the whole of the right one as well.
    void strutPartialBesideAnotherMonitor()
    {
        QCOMPARE(strutPartial(Qt::RightEdge, QRect(1760, 0, 160, 1080), QRect(0, 0, 3840, 1080)),
            (Strut { 0, 2080, 0, 0, 0, 0, 0, 1079, 0, 0, 0, 0 }));
    }
};

QTEST_GUILESS_MAIN(DockTest)
#include "dock_test.moc"
