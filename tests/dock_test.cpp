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

    void sideShelvesStandOnTheRidgesOfTheOthers()
    {
        const QRect screen(1920, 0, 1600, 900);
        const QMargins shelves(160, 32, 124, 58);
        QCOMPARE(shelfRoom(Qt::TopEdge, screen, shelves, Qt::Horizontal), screen);
        QCOMPARE(shelfRoom(Qt::BottomEdge, screen, shelves, Qt::Horizontal), screen);
        QCOMPARE(
            shelfRoom(Qt::LeftEdge, screen, shelves, Qt::Horizontal), QRect(1920, 26, 1600, 822));
        QCOMPARE(shelfRoom(Qt::RightEdge, screen, QMargins(160, 0, 124, 58), Qt::Horizontal),
            QRect(1920, 0, 1600, 848));
        // A closed one is all ridge, and they stand on that.
        QCOMPARE(shelfRoom(Qt::RightEdge, screen, QMargins(0, 6, 124, 6), Qt::Horizontal),
            QRect(1920, 6, 1600, 888));
    }

    void withTheCornersTheSideShelvesHaveTheWholeHeight()
    {
        const QRect screen(1920, 0, 1600, 900);
        const QMargins shelves(160, 32, 6, 58);
        QCOMPARE(shelfRoom(Qt::LeftEdge, screen, shelves, Qt::Vertical), screen);
        QCOMPARE(
            shelfRoom(Qt::BottomEdge, screen, shelves, Qt::Vertical), QRect(2074, 0, 1440, 900));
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
