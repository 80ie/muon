#include "widgets/tasklayout.h"

#include <QTest>

namespace {

Client task(quint32 window, bool pinned, bool minimized, quint64 minimizedOrder = 0)
{
    Client client;
    client.window = window;
    client.pinned = pinned;
    client.minimized = minimized;
    client.minimizedOrder = minimizedOrder;
    return client;
}

Client captured(quint32 window, quint64 minimizedOrder)
{
    Client client = task(window, false, true, minimizedOrder);
    client.thumbnail = QImage(4, 4, QImage::Format_RGB32);
    return client;
}

// 170 wide holds three 48-pixel tiles across. Two pinned, three rows, two minimized with
// captures: 48 of tiles, 4 between them and the rows, 125 of rows.
constexpr int width = 170;
const TaskCounts counts { .pinned = 2, .rows = 3, .thumbnails = 2 };
const TaskSettings settings { .tile = 48, .thumbnailHeight = 136, .thumbnailFloor = 64 };

} // namespace

class TaskLayoutTest : public QObject {
    Q_OBJECT

private slots:
    void orderPutsPinnedFirstAndMinimizedLast()
    {
        const std::vector<Client> order = taskOrder({ task(1, false, true), task(2, false, false),
            task(3, true, true), task(4, false, false), task(5, true, false) });
        std::vector<quint32> windows;
        for (const Client& client : order)
            windows.push_back(client.window);
        QCOMPARE(windows, (std::vector<quint32> { 3, 5, 2, 4, 1 }));
    }

    void countSortsMinimizedByCapture()
    {
        const TaskCounts counted
            = countTasks({ task(1, true, true), task(2, false, true), captured(3, 1) });
        QCOMPARE(counted.pinned, 1);
        QCOMPARE(counted.rows, 1);
        QCOMPARE(counted.thumbnails, 1);
    }

    void tilesFillTheWidth()
    {
        QCOMPARE(tileColumns(width, 48), 3);
        QCOMPARE(tileColumns(width, 32), 5);
        QCOMPARE(tileColumns(4 * 38 - 1, 38), 3);
        QCOMPARE(tileColumns(20, 32), 1);
    }

    void tilesShareOutTheirRows_data()
    {
        using Rows = std::vector<std::vector<int>>;
        QTest::addColumn<int>("pinned");
        QTest::addColumn<Rows>("rows");
        QTest::newRow("1") << 1 << Rows { { 170 } };
        QTest::newRow("2") << 2 << Rows { { 85, 85 } };
        QTest::newRow("4") << 4 << Rows { { 85, 85 }, { 85, 85 } };
        QTest::newRow("5") << 5 << Rows { { 56, 57, 57 }, { 85, 85 } };
        QTest::newRow("7") << 7 << Rows { { 56, 57, 57 }, { 85, 85 }, { 85, 85 } };
    }

    // Each row runs from the left edge to the right one, tiles touching.
    void tilesShareOutTheirRows()
    {
        using Rows = std::vector<std::vector<int>>;
        QFETCH(int, pinned);
        QFETCH(Rows, rows);
        Rows widths;
        int x = width;
        for (const QRect& tile : tileRects(pinned, width, 48)) {
            if (x == width) {
                widths.emplace_back();
                x = 0;
            }
            QCOMPARE(tile, QRect(x, int(widths.size() - 1) * 48, tile.width(), 48));
            widths.back().push_back(tile.width());
            x += tile.width();
        }
        QCOMPARE(x, width);
        QCOMPARE(widths, rows);
    }

    void stripAtEitherEdge()
    {
        const QSize size(width, 400);
        const TaskAreas top = taskAreas(size, counts, settings);
        QCOMPARE(top.tiles, QRect(0, 0, width, 48));
        QCOMPARE(top.rows, QRect(0, 52, width, 348));
        TaskSettings atBottom = settings;
        atBottom.pinnedAtBottom = true;
        const TaskAreas bottom = taskAreas(size, counts, atBottom);
        QCOMPARE(bottom.tiles, QRect(0, 352, width, 48));
        QCOMPARE(bottom.rows, QRect(0, 0, width, 348));
        QCOMPARE(taskAreas(size, { .pinned = 4 }, atBottom).tiles, QRect(0, 304, width, 96));
        QCOMPARE(taskAreas(size, { .rows = 1 }, atBottom).rows, QRect(0, 0, width, 400));
    }

    void naturalAndMinimum()
    {
        QCOMPARE(naturalHeight(width, counts, settings), 48 + 4 + 125 + 2 * (18 + 136));
        QCOMPARE(minimumHeight(width, counts, settings), 48 + 4 + 25);
        QCOMPARE(naturalHeight(width, { }, settings), 0);
        QCOMPARE(naturalHeight(width, { .pinned = 3 }, settings), 48);
        QCOMPARE(naturalHeight(width, { .pinned = 4 }, settings), 96);
        QCOMPARE(naturalHeight(width, { .rows = 1 }, settings), 25);
    }

    void fit_data()
    {
        QTest::addColumn<int>("height");
        QTest::addColumn<TaskFit>("fit");
        QTest::newRow("room to spare") << 600 << TaskFit { 136, 2, 125 + 2 * 154, false };
        QTest::newRow("natural") << 485 << TaskFit { 136, 2, 125 + 2 * 154, false };
        QTest::newRow("thumbnails shrink together")
            << 396 << TaskFit { 91, 2, 125 + 2 * 109, false };
        QTest::newRow("one collapses below the floor")
            << 340 << TaskFit { 136, 1, 125 + 154, false };
        QTest::newRow("the last at the floor") << 259 << TaskFit { 64, 1, 125 + 82, false };
        QTest::newRow("all collapsed") << 258 << TaskFit { 0, 0, 125, false };
        QTest::newRow("rows and tiles just fit") << 177 << TaskFit { 0, 0, 125, false };
        QTest::newRow("rows scroll") << 176 << TaskFit { 0, 0, 125, true };
    }

    void fit()
    {
        QFETCH(int, height);
        QFETCH(TaskFit, fit);
        QCOMPARE(fitTasks(QSize(width, height), counts, settings), fit);
    }

    void fitAtALowerHeight()
    {
        const TaskSettings lower { .tile = 48, .thumbnailHeight = 100, .thumbnailFloor = 64 };
        QCOMPARE(naturalHeight(width, counts, lower), 48 + 4 + 125 + 2 * (18 + 100));
        QCOMPARE(
            fitTasks(QSize(width, 600), counts, lower), (TaskFit { 100, 2, 125 + 2 * 118, false }));
        // A floor above the height acts as the height.
        const TaskSettings low { .tile = 48, .thumbnailHeight = 50, .thumbnailFloor = 64 };
        QCOMPARE(
            fitTasks(QSize(width, 600), counts, low), (TaskFit { 50, 2, 125 + 2 * 68, false }));
    }

    void keptAreTheMostRecentlyMinimized()
    {
        const std::vector<Client> tasks { captured(1, 5), task(2, false, true, 7), captured(3, 2),
            captured(4, 9) };
        QCOMPARE(keptThumbnails(tasks, 2), (std::vector<quint32> { 4, 1 }));
        QCOMPARE(keptThumbnails(tasks, 0), std::vector<quint32> { });
    }
};

QTEST_GUILESS_MAIN(TaskLayoutTest)
#include "tasklayout_test.moc"
