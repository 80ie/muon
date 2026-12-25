#include "sdk/fontgroup.h"
#include "widgets/itemstore.h"
#include "widgets/tasklayout.h"

#include <QTest>

using namespace Qt::StringLiterals;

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
// captures: 49 of tiles, 115 of rows, 1 of face below.
constexpr int width = 170;
const TaskCounts counts { .pinned = 2, .rows = 3, .thumbnails = 2 };
const TaskSettings settings { .tile = 48, .thumbnailHeight = 136, .thumbnailFloor = 64 };
constexpr int button = 22;

} // namespace

class TaskLayoutTest : public QObject {
    Q_OBJECT

private slots:
    void orderPutsPinnedFirst_data()
    {
        QTest::addColumn<bool>("minimizedLast");
        QTest::addColumn<QList<quint32>>("expected");
        QTest::newRow("column") << true << QList<quint32> { 3, 5, 2, 4, 1 };
        QTest::newRow("row keeps the opening order") << false << QList<quint32> { 3, 5, 1, 2, 4 };
    }

    void orderPutsPinnedFirst()
    {
        QFETCH(bool, minimizedLast);
        QFETCH(QList<quint32>, expected);
        QList<quint32> windows;
        for (const Client& client :
            taskOrder({ task(1, false, true), task(2, false, false), task(3, true, true),
                          task(4, false, false), task(5, true, false) },
                minimizedLast))
            windows.append(client.window);
        QCOMPARE(windows, expected);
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
        QCOMPARE(tileColumns(4 * 39 + 1, 38), 4);
        QCOMPARE(tileColumns(4 * 39, 38), 3);
        QCOMPARE(tileColumns(20, 32), 1);
    }

    void tilesShareOutTheirRows_data()
    {
        using Rows = std::vector<std::vector<int>>;
        QTest::addColumn<int>("pinned");
        QTest::addColumn<Rows>("rows");
        QTest::newRow("1") << 1 << Rows { { 168 } };
        QTest::newRow("2") << 2 << Rows { { 83, 84 } };
        QTest::newRow("4") << 4 << Rows { { 83, 84 }, { 83, 84 } };
        QTest::newRow("5") << 5 << Rows { { 55, 55, 56 }, { 83, 84 } };
        QTest::newRow("7") << 7 << Rows { { 55, 55, 56 }, { 83, 84 }, { 83, 84 } };
    }

    // Each row runs from a pixel in from the left edge to a pixel short of the right one, a pixel
    // between tiles and between rows.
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
                x = 1;
            }
            QCOMPARE(tile, QRect(x, 1 + int(widths.size() - 1) * 49, tile.width(), 48));
            widths.back().push_back(tile.width());
            x += tile.width() + 1;
        }
        QCOMPARE(x, width);
        QCOMPARE(widths, rows);
    }

    void stripAtTheTop()
    {
        const QSize size(width, 400);
        const TaskAreas areas = taskAreas(size, counts, settings);
        QCOMPARE(areas.tiles, QRect(0, 0, width, 49));
        QCOMPARE(areas.rows, QRect(0, 49, width, 350));
    }

    void naturalAndMinimum()
    {
        QCOMPARE(naturalHeight(width, counts, settings, button), 49 + 115 + 2 * (11 + 136) + 1);
        QCOMPARE(minimumHeight(width, counts, settings, button), 49 + 23 + 1);
        QCOMPARE(naturalHeight(width, { }, settings, button), 0);
        QCOMPARE(naturalHeight(width, { .pinned = 3 }, settings, button), 49 + 1);
        QCOMPARE(naturalHeight(width, { .pinned = 4 }, settings, button), 2 * 49 + 1);
        QCOMPARE(naturalHeight(width, { .rows = 1 }, settings, button), 24);
        QCOMPARE(naturalHeight(width, { .rows = 3 }, settings, button), 70);
    }

    void fit_data()
    {
        QTest::addColumn<int>("height");
        QTest::addColumn<TaskFit>("fit");
        QTest::newRow("room to spare") << 600 << TaskFit { 136, 2, 115 + 2 * 147, false };
        QTest::newRow("natural") << 459 << TaskFit { 136, 2, 115 + 2 * 147, false };
        QTest::newRow("thumbnails shrink together")
            << 365 << TaskFit { 89, 2, 115 + 2 * 100, false };
        QTest::newRow("one collapses below the floor")
            << 313 << TaskFit { 136, 1, 115 + 147, false };
        QTest::newRow("the last at the floor") << 240 << TaskFit { 64, 1, 115 + 75, false };
        QTest::newRow("all collapsed") << 239 << TaskFit { 0, 0, 115, false };
        QTest::newRow("rows and tiles just fit") << 165 << TaskFit { 0, 0, 115, false };
        QTest::newRow("rows scroll") << 164 << TaskFit { 0, 0, 115, true };
    }

    void fit()
    {
        QFETCH(int, height);
        QFETCH(TaskFit, fit);
        QCOMPARE(fitTasks(QSize(width, height), counts, settings, button), fit);
    }

    void fitAtALowerHeight()
    {
        const TaskSettings lower { .tile = 48, .thumbnailHeight = 100, .thumbnailFloor = 64 };
        QCOMPARE(naturalHeight(width, counts, lower, button), 49 + 115 + 2 * (11 + 100) + 1);
        QCOMPARE(fitTasks(QSize(width, 600), counts, lower, button),
            (TaskFit { 100, 2, 115 + 2 * 111, false }));
        // A floor above the height acts as the height.
        const TaskSettings low { .tile = 48, .thumbnailHeight = 50, .thumbnailFloor = 64 };
        QCOMPARE(fitTasks(QSize(width, 600), counts, low, button),
            (TaskFit { 50, 2, 115 + 2 * 61, false }));
    }

    void rowsTakeTheButtonsHeight()
    {
        constexpr int tall = 30;
        QCOMPARE(naturalHeight(width, counts, settings, tall), 49 + 5 * 31 + 2 * (11 + 136) + 1);
        QCOMPARE(minimumHeight(width, counts, settings, tall), 49 + 31 + 1);
        const auto fit
            = [](int height) { return fitTasks(QSize(width, height), counts, settings, tall); };
        QCOMPARE(fit(600), (TaskFit { 136, 2, 5 * 31 + 2 * 147, false }));
        QCOMPARE(fit(498), (TaskFit { 135, 2, 5 * 31 + 2 * 146, false }));
        QCOMPARE(fit(205), (TaskFit { 0, 0, 5 * 31, false }));
        QCOMPARE(fit(204), (TaskFit { 0, 0, 5 * 31, true }));
    }

    void keptAreTheMostRecentlyMinimized()
    {
        const std::vector<Client> tasks { captured(1, 5), task(2, false, true, 7), captured(3, 2),
            captured(4, 9) };
        QCOMPARE(keptThumbnails(tasks, 2), (std::vector<quint32> { 4, 1 }));
        QCOMPARE(keptThumbnails(tasks, 0), std::vector<quint32> { });
    }

    void settingsComeFromTheStore()
    {
        ItemStore store(u"tasks"_s,
            { { u"taskHeight"_s, u"30"_s }, { u"tile"_s, u"60"_s }, { u"thumbnail"_s, u"100"_s },
                { u"floor"_s, u"40"_s }, { u"themeIcons"_s, u"true"_s } });
        QCOMPARE(readTaskSettings(store),
            (TaskSettings { .taskHeight = 30,
                .tile = 60,
                .thumbnailHeight = 100,
                .thumbnailFloor = 40,
                .themeIcons = true }));
    }

    void settingsDefaultToTheSpecs()
    {
        ItemStore empty(u"tasks"_s, { });
        const TaskSettings defaults = readTaskSettings(empty);
        QCOMPARE(defaults.taskHeight, 24);
        QCOMPARE(defaults.tile, 32);
        QCOMPARE(defaults.thumbnailHeight, 136);
        QCOMPARE(defaults.thumbnailFloor, 80);
        QVERIFY(!defaults.themeIcons);
        QCOMPARE(defaults, TaskSettings());
    }

    void theTitleFontIsKeptInTheStore()
    {
        ItemStore empty(u"tasks"_s, { });
        QCOMPARE(readTaskSettings(empty).titleFont, paint::FontParts());

        const paint::FontParts parts { u"Fixed"_s, u"Bold"_s, paint::FontQuality::Smooth, 14 };
        ItemStore written(u"tasks"_s, { });
        written.set(fontValues(u"title"_s, parts));
        QCOMPARE(readTaskSettings(written).titleFont, parts);

        ItemStore store(u"tasks"_s, { { u"titleFont"_s, u"Fixed"_s }, { u"titlePoints"_s, 14 } });
        QCOMPARE(readTaskSettings(store).titleFont,
            (paint::FontParts { .family = u"Fixed"_s, .points = 14 }));
    }

    void badSettingsFallBack_data()
    {
        QTest::addColumn<QString>("key");
        QTest::addColumn<QString>("text");
        QTest::newRow("taskHeight too small") << u"taskHeight"_s << u"21"_s;
        QTest::newRow("taskHeight too large") << u"taskHeight"_s << u"65"_s;
        QTest::newRow("themeIcons") << u"themeIcons"_s << u"maybe"_s;
        QTest::newRow("tile") << u"tile"_s << u"big"_s;
        QTest::newRow("thumbnail") << u"thumbnail"_s << u"0"_s;
        QTest::newRow("floor") << u"floor"_s << u"-1"_s;
    }

    void badSettingsFallBack()
    {
        QFETCH(QString, key);
        QFETCH(QString, text);
        ItemStore store(u"tasks"_s, { { key, text } });
        QTest::ignoreMessage(QtWarningMsg, qPrintable(u"tasks/%1: bad value"_s.arg(key)));
        QCOMPARE(readTaskSettings(store), TaskSettings());
    }

    void theOldKeysAreDropped()
    {
        ItemStore store(u"tasks"_s,
            { { u"tile"_s, u"60"_s }, { u"pinnedAtBottom"_s, u"true"_s },
                { u"minimizedAtBottom"_s, u"yes"_s } });
        QCOMPARE(readTaskSettings(store).tile, 60);
        QCOMPARE(store.values(), (QVariantMap { { u"tile"_s, u"60"_s } }));
    }
};

QTEST_GUILESS_MAIN(TaskLayoutTest)
#include "tasklayout_test.moc"
