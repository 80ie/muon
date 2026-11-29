#include "widgets/worldlayout.h"

#include <QTest>

Q_DECLARE_METATYPE(PageGrid)
Q_DECLARE_METATYPE(WorldFrames)

namespace {

const QSize screen(1600, 900);

} // namespace

class WorldLayoutTest : public QObject {
    Q_OBJECT

private slots:
    void layout_data()
    {
        QTest::addColumn<int>("width");
        QTest::addColumn<PageGrid>("grid");
        QTest::addColumn<int>("cell");
        QTest::addColumn<QRect>("lattice");
        QTest::addColumn<int>("height");
        // Photon's, measured: 3x3 cells of 38 in a pane 129 square.
        QTest::newRow("photon") << 129 << PageGrid { 3, 3 } << 38 << QRect(5, 5, 118, 118) << 129;
        QTest::newRow("room over")
            << 154 << PageGrid { 3, 3 } << 46 << QRect(5, 5, 142, 142) << 153;
        QTest::newRow("centred") << 130 << PageGrid { 3, 3 } << 38 << QRect(5, 5, 118, 118) << 129;
        QTest::newRow("grown a cell")
            << 132 << PageGrid { 3, 3 } << 39 << QRect(5, 5, 121, 121) << 132;
        QTest::newRow("one page") << 129 << PageGrid { 1, 1 } << 116 << QRect(5, 5, 118, 118)
                                  << 129;
        QTest::newRow("a row") << 129 << PageGrid { 4, 1 } << 28 << QRect(5, 5, 117, 30) << 41;
        QTest::newRow("a row, centred")
            << 131 << PageGrid { 4, 1 } << 28 << QRect(6, 5, 117, 30) << 41;
        QTest::newRow("a column") << 129 << PageGrid { 1, 3 } << 116 << QRect(5, 5, 118, 352)
                                  << 363;
        QTest::newRow("too narrow") << 10 << PageGrid { 3, 3 } << 1 << QRect(5, 5, 7, 7) << 18;
    }

    void layout()
    {
        QFETCH(int, width);
        QFETCH(PageGrid, grid);
        QFETCH(int, cell);
        QFETCH(QRect, lattice);
        QFETCH(int, height);
        const WorldLayout layout = worldLayout(width, grid, screen);
        QCOMPARE(layout.cell, cell);
        QCOMPARE(layout.grid, lattice);
        QCOMPARE(layout.height, height);
    }

    void cellsAreSquareWhateverTheScreen()
    {
        QCOMPARE(worldLayout(129, { 3, 3 }, screen).cell,
            worldLayout(129, { 3, 3 }, { 900, 1600 }).cell);
    }

    void cellsStandOnTheLattice()
    {
        const WorldLayout layout = worldLayout(129, { 3, 3 }, screen);
        QCOMPARE(worldCell(layout, { 0, 0 }), QRect(6, 6, 38, 38));
        QCOMPARE(worldCell(layout, { 1, 0 }), QRect(45, 6, 38, 38));
        QCOMPARE(worldCell(layout, { 2, 2 }), QRect(84, 84, 38, 38));
    }

    void aPressFindsItsPage_data()
    {
        QTest::addColumn<QPoint>("at");
        QTest::addColumn<bool>("found");
        QTest::addColumn<QPoint>("page");
        QTest::newRow("first cell") << QPoint(6, 6) << true << QPoint(0, 0);
        QTest::newRow("lattice corner") << QPoint(5, 5) << true << QPoint(0, 0);
        QTest::newRow("last pixel of a cell") << QPoint(43, 43) << true << QPoint(0, 0);
        QTest::newRow("line before the next") << QPoint(44, 10) << true << QPoint(1, 0);
        QTest::newRow("last cell") << QPoint(121, 121) << true << QPoint(2, 2);
        QTest::newRow("line after the last") << QPoint(122, 10) << false << QPoint();
        QTest::newRow("outline") << QPoint(4, 10) << false << QPoint();
        QTest::newRow("etch") << QPoint(3, 10) << false << QPoint();
        QTest::newRow("outside") << QPoint(200, 10) << false << QPoint();
    }

    void aPressFindsItsPage()
    {
        QFETCH(QPoint, at);
        QFETCH(bool, found);
        QFETCH(QPoint, page);
        const std::optional<QPoint> hit = worldPageAt(worldLayout(129, { 3, 3 }, screen), at);
        QCOMPARE(hit.has_value(), found);
        if (found)
            QCOMPARE(*hit, page);
    }

    // The 36 pixels inside a cell's ring stand for a page.
    void areasScaleIntoTheCells_data()
    {
        QTest::addColumn<QRect>("area");
        QTest::addColumn<QRect>("drawn");
        QTest::newRow("the first page") << QRect(0, 0, 1600, 900) << QRect(7, 7, 36, 36);
        QTest::newRow("the middle page") << QRect(1600, 900, 1600, 900) << QRect(46, 46, 36, 36);
        QTest::newRow("the last page") << QRect(3200, 1800, 1600, 900) << QRect(85, 85, 36, 36);
        QTest::newRow("a window") << QRect(800, 450, 400, 225) << QRect(25, 25, 9, 9);
        QTest::newRow("across two pages") << QRect(1500, 0, 200, 100) << QRect(40, 7, 9, 4);
        QTest::newRow("a pixel") << QRect(100, 100, 1, 1) << QRect(9, 11, 1, 1);
        QTest::newRow("before the desktop") << QRect(-1600, 0, 1600, 900) << QRect(-32, 7, 36, 36);
    }

    void areasScaleIntoTheCells()
    {
        QFETCH(QRect, area);
        QFETCH(QRect, drawn);
        QCOMPARE(worldArea(worldLayout(129, { 3, 3 }, screen), area), drawn);
    }

    void framesShowWindowsByMode_data()
    {
        QTest::addColumn<int>("width");
        QTest::addColumn<WorldFrames>("frames");
        QTest::addColumn<bool>("shown");
        // A cell is 17 px at 68 wide and 18 at 69.
        QTest::newRow("always small") << 68 << WorldFrames::Always << true;
        QTest::newRow("never") << 129 << WorldFrames::Never << false;
        QTest::newRow("by size small") << 68 << WorldFrames::BySize << false;
        QTest::newRow("by size limit") << 69 << WorldFrames::BySize << true;
        QTest::newRow("by size large") << 129 << WorldFrames::BySize << true;
    }

    void framesShowWindowsByMode()
    {
        QFETCH(int, width);
        QFETCH(WorldFrames, frames);
        QFETCH(bool, shown);
        QCOMPARE(showsWindows(worldLayout(width, { 3, 3 }, screen), frames), shown);
    }

    // The body lies 2 px in on the sides and bottom and 3 under the top.
    void anIconSitsInTheMiddleOfTheBody()
    {
        QCOMPARE(worldIconRect(QRect(10, 20, 24, 25)), QRect(14, 25, 16, 16));
        QCOMPARE(worldIconRect(QRect(0, 0, 21, 22)), QRect(2, 3, 16, 16));
    }

    void anIconNeedsRoomForAllOfItself()
    {
        QVERIFY(!worldIconRect(QRect(0, 0, 19, 40)));
        QVERIFY(!worldIconRect(QRect(0, 0, 40, 20)));
        QVERIFY(worldIconRect(QRect(0, 0, 20, 21)));
    }

    void aViewportOnAPageOutlinesItsCell()
    {
        const WorldLayout layout = worldLayout(129, { 3, 3 }, screen);
        QCOMPARE(worldViewport(layout, { 1600, 900 }), worldCell(layout, { 1, 1 }));
        QCOMPARE(worldViewport(layout, { 0, 0 }), worldCell(layout, { 0, 0 }));
    }

    void aViewportBetweenPagesOutlinesWhatItCovers()
    {
        const WorldLayout layout = worldLayout(129, { 3, 3 }, screen);
        QCOMPARE(worldViewport(layout, { 800, 450 }), QRect(QPoint(24, 24), QPoint(64, 64)));
    }

    void aPixelInACellStandsForWhatIsDrawnThere()
    {
        const WorldLayout layout = worldLayout(129, { 3, 3 }, screen);
        for (int row = 0; row < 3; ++row) {
            for (int column = 0; column < 3; ++column) {
                const QRect inside = worldCell(layout, { column, row }).adjusted(1, 1, -1, -1);
                for (int x = inside.left(); x <= inside.right(); ++x) {
                    const QPoint at(x, inside.top() + x - inside.left());
                    QCOMPARE(
                        worldArea(layout, QRect(worldPoint(layout, at), QSize(1, 1))).topLeft(),
                        at);
                }
            }
        }
    }

    void theLinesBetweenCellsStandForTheEdgeOfAPage_data()
    {
        QTest::addColumn<int>("x");
        QTest::addColumn<int>("desktop");
        QTest::newRow("the lattice before the first") << 5 << 0;
        QTest::newRow("the ring of the first") << 6 << 0;
        QTest::newRow("the first page's start") << 7 << 0;
        QTest::newRow("a ring") << 43 << 1600;
        QTest::newRow("the lattice") << 44 << 1600;
        QTest::newRow("the next ring") << 45 << 1600;
        QTest::newRow("the next page's start") << 46 << 1600;
        QTest::newRow("the lattice after the last") << 122 << 4800;
    }

    void theLinesBetweenCellsStandForTheEdgeOfAPage()
    {
        QFETCH(int, x);
        QFETCH(int, desktop);
        QCOMPARE(worldPoint(worldLayout(129, { 3, 3 }, screen), { x, 20 }).x(), desktop);
    }

    // A window near a page's right edge dragged a cell over lands on the next page, not past it.
    void aDragOfACellIsAPage()
    {
        const WorldLayout layout = worldLayout(129, { 3, 3 }, screen);
        const QPoint from(41, 20);
        QCOMPARE(worldPoint(layout, from + QPoint(39, 39)) - worldPoint(layout, from),
            QPoint(1600, 900));
        QCOMPARE(
            worldPoint(layout, from + QPoint(78, 0)) - worldPoint(layout, from), QPoint(3200, 0));
    }

    void thePressFindsTheTopmostWindow_data()
    {
        QTest::addColumn<QPoint>("at");
        QTest::addColumn<quint32>("window");
        // Drawn at (1,7) 13x36 across the grid's edge, (7,7) 36x36 over it, (25,25) 9x9 on top.
        QTest::newRow("the top") << QPoint(30, 30) << quint32(2);
        QTest::newRow("under it") << QPoint(10, 10) << quint32(1);
        QTest::newRow("a last pixel") << QPoint(42, 42) << quint32(1);
        QTest::newRow("a desk") << QPoint(60, 60) << quint32(0);
        QTest::newRow("off the grid") << QPoint(2, 10) << quint32(0);
        QTest::newRow("on the grid's edge") << QPoint(5, 10) << quint32(3);
    }

    void thePressFindsTheTopmostWindow()
    {
        QFETCH(QPoint, at);
        QFETCH(quint32, window);
        const std::vector<WorldWindow> windows { { QRect(-100, 0, 400, 900), false, 3 },
            { QRect(0, 0, 1600, 900), false, 1 }, { QRect(800, 450, 400, 225), true, 2 } };
        const std::optional<WorldWindow> hit
            = worldWindowAt(worldLayout(129, { 3, 3 }, screen), windows, at);
        QCOMPARE(hit ? hit->window : 0, window);
    }
};

QTEST_GUILESS_MAIN(WorldLayoutTest)
#include "worldlayout_test.moc"
