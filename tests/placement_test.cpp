#include "settings/placement.h"

#include <QSignalSpy>
#include <QTest>

Q_DECLARE_METATYPE(std::optional<Qt::Edge>)

class PlacementTest : public QObject {
    Q_OBJECT

private slots:
    void edgeAt_data()
    {
        QTest::addColumn<QPoint>("pos");
        QTest::addColumn<std::optional<Qt::Edge>>("edge");
        QTest::newRow("left") << QPoint(6, 45) << std::optional(Qt::LeftEdge);
        QTest::newRow("right") << QPoint(84, 45) << std::optional(Qt::RightEdge);
        QTest::newRow("top") << QPoint(45, 6) << std::optional(Qt::TopEdge);
        QTest::newRow("bottom") << QPoint(45, 84) << std::optional(Qt::BottomEdge);
        QTest::newRow("outer outline") << QPoint(0, 45) << std::optional(Qt::LeftEdge);
        QTest::newRow("corner") << QPoint(6, 6) << std::optional<Qt::Edge>();
        QTest::newRow("far corner") << QPoint(84, 84) << std::optional<Qt::Edge>();
        QTest::newRow("desktop") << QPoint(45, 45) << std::optional<Qt::Edge>();
    }

    void edgeAt()
    {
        QFETCH(QPoint, pos);
        QFETCH(std::optional<Qt::Edge>, edge);
        QCOMPARE(Placement::edgeAt(pos), edge);
    }

    void choosesAnyEdgeThatIsNotTaken()
    {
        Placement placement(nullptr);
        placement.setTaken({ Qt::LeftEdge });
        QSignalSpy chosen(&placement, &Placement::chosen);
        QTest::mouseClick(&placement, Qt::LeftButton, { }, QPoint(6, 45));
        QTest::mouseClick(&placement, Qt::LeftButton, { }, QPoint(84, 45));
        QCOMPARE(chosen.count(), 0);
        QTest::mouseClick(&placement, Qt::LeftButton, { }, QPoint(45, 6));
        QCOMPARE(placement.edge(), Qt::TopEdge);
        QTest::mouseClick(&placement, Qt::LeftButton, { }, QPoint(45, 84));
        QCOMPARE(chosen.count(), 2);
        QCOMPARE(placement.edge(), Qt::BottomEdge);
    }
};

QTEST_MAIN(PlacementTest)
#include "placement_test.moc"
