#include "panel/layout.h"

#include <QTest>

namespace {

constexpr int gap = 4;

std::vector<QRect> layout(int height, const std::vector<SlotLengths>& heights)
{
    const std::vector<int> gaps(heights.size() - 1, gap);
    return layoutSlots(QRect(0, 0, 100, height), gaps, heights);
}

} // namespace

class LayoutTest : public QObject {
    Q_OBJECT

private slots:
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

    void standardThicknessHoldsWholeTraySlotsAndTaskRows()
    {
        const auto at
            = [](Qt::Edge edge, int thickness) { return standardThickness(thickness, edge); };
        QCOMPARE(at(Qt::RightEdge, 160), 150);
        QCOMPARE(at(Qt::LeftEdge, 136), 124);
        QCOMPARE(at(Qt::LeftEdge, 137), 150);
        QCOMPARE(at(Qt::RightEdge, 0), 98);
        QCOMPARE(at(Qt::RightEdge, 1000), 410);
        QCOMPARE(at(Qt::BottomEdge, 0), 32);
        QCOMPARE(at(Qt::TopEdge, 44), 32);
        QCOMPARE(at(Qt::BottomEdge, 45), 58);
        QCOMPARE(at(Qt::BottomEdge, 90), 84);
        QCOMPARE(at(Qt::BottomEdge, 1000), 136);
    }

    void aDragNearTheEdgeCloses()
    {
        QCOMPARE(draggedThickness(0, Qt::LeftEdge, true), closedThickness);
        QCOMPARE(draggedThickness(-40, Qt::RightEdge, false), closedThickness);
        QCOMPARE(draggedThickness(51, Qt::LeftEdge, true), closedThickness);
        QCOMPARE(draggedThickness(52, Qt::LeftEdge, true), 98);
        QCOMPARE(draggedThickness(52, Qt::LeftEdge, false), 98);
        QCOMPARE(draggedThickness(137, Qt::LeftEdge, true), 150);
        QCOMPARE(draggedThickness(137, Qt::LeftEdge, false), 137);
        QCOMPARE(draggedThickness(18, Qt::BottomEdge, true), closedThickness);
        QCOMPARE(draggedThickness(19, Qt::BottomEdge, true), 32);
        QCOMPARE(draggedThickness(1000, Qt::BottomEdge, false), 136);
    }

    void naturalHeightsFromTheTop()
    {
        const auto rects = layout(200, { { 30, 20, false }, { 40, 40, false } });
        QCOMPARE(rects, (std::vector<QRect> { { 0, 0, 100, 30 }, { 0, 34, 100, 40 } }));
    }

    void spareSplitsEvenly()
    {
        // 85 left over: the first taker gets the odd pixel, and the last slot ends at the bottom.
        const auto rects = layout(201,
            { { 30, 30, false }, { 10, 5, true }, { 20, 20, false }, { 10, 5, true },
                { 30, 30, false } });
        QCOMPARE(rects,
            (std::vector<QRect> { { 0, 0, 100, 30 }, { 0, 34, 100, 53 }, { 0, 91, 100, 20 },
                { 0, 115, 100, 52 }, { 0, 171, 100, 30 } }));
    }

    void spareTakersShrinkFirst()
    {
        const auto rects = layout(100, { { 40, 30, false }, { 50, 20, true }, { 40, 10, true } });
        QCOMPARE(rects,
            (std::vector<QRect> { { 0, 0, 100, 40 }, { 0, 44, 100, 31 }, { 0, 79, 100, 21 } }));
    }

    void othersShrinkOnceSpareTakersAreAtMinimum()
    {
        // 38 too tall: the taker gives its 5, the first slot its last 10, the third the rest.
        const auto rects = layout(100, { { 40, 30, false }, { 50, 45, true }, { 40, 10, false } });
        QCOMPARE(rects,
            (std::vector<QRect> { { 0, 0, 100, 30 }, { 0, 34, 100, 45 }, { 0, 83, 100, 17 } }));
    }

    void eachGapKeepsItsOwnHeight()
    {
        const std::vector<int> gaps { 0, 7 };
        const std::vector<SlotLengths> heights { { 20, 20, false }, { 10, 5, true },
            { 20, 20, false } };
        const auto rects = layoutSlots(QRect(0, 0, 100, 100), gaps, heights);
        QCOMPARE(rects,
            (std::vector<QRect> { { 0, 0, 100, 20 }, { 0, 20, 100, 53 }, { 0, 80, 100, 20 } }));
    }

    void overflowRunsPastTheBottom()
    {
        const auto rects = layout(100, { { 40, 30, false }, { 50, 45, true }, { 40, 35, false } });
        QCOMPARE(rects,
            (std::vector<QRect> { { 0, 0, 100, 30 }, { 0, 34, 100, 45 }, { 0, 83, 100, 35 } }));
    }

    void slotsPastTheBottomAreCutOff()
    {
        const QRect area(0, 0, 100, 100);
        const std::vector<QRect> rects { { 0, 0, 100, 60 }, { 0, 60, 100, 40 }, { 0, 100, 100, 20 },
            { 0, 120, 100, 20 } };
        QCOMPARE(cutOffSlots(area, rects), (std::vector<std::size_t> { 2, 3 }));
        QVERIFY(cutOffSlots(area, { }).empty());
    }

    void aSlotCutAtTheBottomIsCutOff()
    {
        const std::vector<QRect> rects { { 0, 0, 100, 60 }, { 0, 60, 100, 41 } };
        QCOMPARE(cutOffSlots(QRect(0, 0, 100, 100), rects), (std::vector<std::size_t> { 1 }));
    }
};

QTEST_GUILESS_MAIN(LayoutTest)
#include "layout_test.moc"
