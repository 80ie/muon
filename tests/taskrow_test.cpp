#include "widgets/taskrow.h"

#include <QTest>

namespace {

constexpr TaskCounts buttons(int rows, int pinned = 0)
{
    return { .pinned = pinned, .rows = rows };
}

QList<QRect> list(const std::vector<QRect>& rects) { return { rects.begin(), rects.end() }; }

} // namespace

class TaskRowTest : public QObject {
    Q_OBJECT

private slots:
    void buttons_data()
    {
        QTest::addColumn<QSize>("size");
        QTest::addColumn<int>("windows");
        QTest::addColumn<int>("button");
        QTest::addColumn<int>("natural");
        QTest::addColumn<QList<QRect>>("rects");
        QTest::newRow("Photon's one row") << QSize(505, 24) << 4 << 22 << 505
                                          << QList<QRect> { { 1, 1, 125, 22 }, { 127, 1, 125, 22 },
                                                 { 253, 1, 125, 22 }, { 379, 1, 125, 22 } };
        QTest::newRow("two rows, filled down first")
            << QSize(379, 50) << 5 << 22 << 379
            << QList<QRect> { { 1, 1, 125, 22 }, { 1, 24, 125, 22 }, { 127, 1, 125, 22 },
                   { 127, 24, 125, 22 }, { 253, 1, 125, 22 } };
        QTest::newRow("no wider than 125")
            << QSize(600, 24) << 1 << 22 << 127 << QList<QRect> { { 1, 1, 125, 22 } };
        QTest::newRow("squeezed") << QSize(101, 24) << 4 << 22 << 505
                                  << QList<QRect> { { 1, 1, 24, 22 }, { 26, 1, 24, 22 },
                                         { 51, 1, 24, 22 }, { 76, 1, 24, 22 } };
        QTest::newRow("no room at all")
            << QSize(3, 24) << 2 << 22 << 253 << QList<QRect> { { 1, 1, 0, 22 }, { 2, 1, 0, 22 } };
        QTest::newRow("a tall font") << QSize(253, 50) << 2 << 30 << 253
                                     << QList<QRect> { { 1, 1, 125, 30 }, { 127, 1, 125, 30 } };
    }

    void buttons()
    {
        QFETCH(QSize, size);
        QFETCH(int, windows);
        QFETCH(int, button);
        QFETCH(int, natural);
        QFETCH(QList<QRect>, rects);
        const TaskCounts counts = ::buttons(windows);
        QCOMPARE(list(taskRow(size, counts, { }, button).buttons), rects);
        QCOMPARE(taskRowWidth(size.height(), counts, { }, button), natural);
    }

    void tiles_data()
    {
        QTest::addColumn<int>("height");
        QTest::addColumn<int>("tile");
        QTest::addColumn<QList<QRect>>("rects");
        QTest::addColumn<int>("firstButton");
        QTest::newRow("one row, 32")
            << 24 << 32 << QList<QRect> { { 1, 1, 22, 22 }, { 24, 1, 22, 22 }, { 47, 1, 22, 22 } }
            << 70;
        QTest::newRow("two rows, 32")
            << 50 << 32 << QList<QRect> { { 1, 1, 45, 45 }, { 47, 1, 45, 45 }, { 93, 1, 45, 45 } }
            << 139;
        QTest::newRow("two rows, 22")
            << 50 << 22 << QList<QRect> { { 1, 1, 22, 22 }, { 1, 24, 22, 22 }, { 24, 1, 22, 22 } }
            << 47;
        QTest::newRow("three rows, 32, uneven")
            << 76 << 32 << QList<QRect> { { 1, 1, 33, 33 }, { 1, 35, 34, 34 }, { 36, 1, 33, 33 } }
            << 71;
        QTest::newRow("three rows, 22")
            << 76 << 22 << QList<QRect> { { 1, 1, 22, 22 }, { 1, 24, 22, 22 }, { 1, 47, 22, 22 } }
            << 24;
    }

    void tiles()
    {
        QFETCH(int, height);
        QFETCH(int, tile);
        QFETCH(QList<QRect>, rects);
        QFETCH(int, firstButton);
        const TaskSettings settings { .tile = tile };
        const TaskCounts counts = ::buttons(1, 3);
        const TaskRow row = taskRow(QSize(400, height), counts, settings, 22);
        QCOMPARE(list(row.tiles), rects);
        QCOMPARE(row.buttons.front().left(), firstButton);
        QCOMPARE(taskRowWidth(height, counts, settings, 22), firstButton + 126);
    }

    void theMinimumIsTheTilesAndOneButton()
    {
        QCOMPARE(minimumTaskRowWidth(24, ::buttons(9, 1), { }, 22), 1 + 23 + 35);
        QCOMPARE(minimumTaskRowWidth(24, ::buttons(0, 1), { }, 22), 24);
        QCOMPARE(minimumTaskRowWidth(24, ::buttons(0), { }, 22), 1);
        QCOMPARE(taskRowWidth(24, ::buttons(0), { }, 22), 1);
    }
};

QTEST_GUILESS_MAIN(TaskRowTest)
#include "taskrow_test.moc"
