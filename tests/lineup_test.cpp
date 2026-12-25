#include "paint/font.h"
#include "paint/titlebar.h"
#include "palette/palette.h"
#include "panel/config.h"
#include "panel/group.h"
#include "panel/lineup.h"
#include "plugindir.h"
#include "widgets/catalog.h"
#include "widgets/shelfwidget.h"

#include <QPointer>
#include <QSignalSpy>
#include <QTest>

using namespace Qt::StringLiterals;

namespace {

// 40 tall in a column; `length` wide in a row, down to 20.
class Item : public ShelfWidget {
public:
    Item(int length, QWidget* parent)
        : ShelfWidget(parent)
        , m_length(length)
    {
    }

    QString id() const override { return u"item"_s; }
    int heightForWidth(int) const override { return 40; }
    int widthForHeight(int) const override { return m_length; }
    int minimumWidthForHeight(int) const override { return 20; }
    void setSide(Qt::Edge edge) override { side = edge; }

    Qt::Edge side = Qt::RightEdge;

private:
    int m_length;
};

// As the separator: no length of its own, the spare room and no box.
class Room : public ShelfWidget {
public:
    using ShelfWidget::ShelfWidget;

    QString id() const override { return u"room"_s; }
    int heightForWidth(int) const override { return 0; }
    int widthForHeight(int) const override { return 0; }
    bool wantsSpare() const override { return true; }
    bool wantsBox() const override { return false; }
    bool wantsSpacing() const override { return false; }
};

ShelfWidget* make(const QString& id, QWidget* parent)
{
    if (id == u"room"_s)
        return new Room(parent);
    return new Item(id == u"wide"_s ? 300 : 30, parent);
}

// A shelf along the bottom, 30 thick, holding `order`.
struct Row {
    explicit Row(const QStringList& order, int width = 400, Config given = { },
        const QStringList& plugins = { })
        : config(std::move(given))
        , catalog(plugins)
    {
        lineup.setSide(Qt::BottomEdge);
        lineup.resize(width, 30);
        lineup.arrange(order, { });
    }

    Item* item(const QString& id) const { return static_cast<Item*>(lineup.widget(id)); }
    // Where the widget of `id` is in the lineup.
    QRect at(const QString& id) const
    {
        const QWidget* widget = lineup.holder(id).widget(id);
        return { widget->mapTo(&lineup, QPoint()), widget->size() };
    }

    Config config;
    const Palette palette;
    const Catalog catalog;
    std::map<QString, QPoint> windowPositions;
    Lineup lineup { palette, catalog, config, make, windowPositions, nullptr };
};

int titleLength(const QString& name)
{
    QFont bold = paint::font(paint::textChoice());
    bold.setBold(true);
    return paint::titlebarLength(name, bold);
}

Config grouped()
{
    Config config;
    config.setGroupItems(u"group"_s, { u"a"_s, u"b"_s });
    return config;
}

} // namespace

class LineupTest : public QObject {
    Q_OBJECT

private slots:
    void initTestCase() { paint::addFonts(); }

    void itemsLieAlongTheRow_data()
    {
        QTest::addColumn<int>("spacing");
        QTest::addColumn<int>("first");
        QTest::addColumn<int>("second");
        QTest::addColumn<int>("length");
        QTest::newRow("touching") << 0 << 1 << 33 << 64;
        QTest::newRow("spaced") << 2 << 3 << 42 << 75;
    }

    void itemsLieAlongTheRow()
    {
        QFETCH(int, spacing);
        QFETCH(int, first);
        QFETCH(int, second);
        QFETCH(int, length);
        Row row({ u"a"_s, u"b"_s });
        row.lineup.setSpacing(spacing);
        QCOMPARE(row.at(u"a"_s), QRect(first, 1, 30, 28));
        QCOMPARE(row.at(u"b"_s), QRect(second, 1, 30, 28));
        QCOMPARE(row.lineup.naturalLength(30), length);
        QCOMPARE(row.lineup.minimumLength(30), length - 20);
    }

    void aRuleStandsBetweenSpacedItems()
    {
        Row row({ u"a"_s, u"b"_s });
        row.lineup.setSpacing(2);
        const QImage image = row.lineup.grab().toImage();
        for (const int y : { 0, 29 }) {
            QCOMPARE(image.pixel(36, y), row.palette.tone(-4).rgb());
            QCOMPARE(image.pixel(38, y), row.palette.tone(2).rgb());
        }
    }

    void paddingIsLeftAndRight()
    {
        Row row({ u"a"_s, u"b"_s });
        row.lineup.setPadding(u"a"_s, 6);
        QCOMPARE(row.at(u"a"_s), QRect(7, 1, 30, 28));
        QCOMPARE(row.at(u"b"_s).x(), 45);
    }

    void theSeparatorTakesTheRest()
    {
        Row row({ u"a"_s, u"room"_s, u"b"_s }, 200);
        QCOMPARE(row.at(u"room"_s), QRect(32, 0, 136, 30));
        QCOMPARE(row.at(u"b"_s), QRect(169, 1, 30, 28));
    }

    void aTitlebarIsAtTheLeftEndAndCollapsesToItself()
    {
        Row row({ u"a"_s, u"b"_s });
        row.lineup.setTitlebar(u"a"_s, true);
        const int title = titleLength(u"a"_s);
        QCOMPARE(row.at(u"a"_s), QRect(title + 1, 1, 30, 28));
        // Below the 19 rows of a column's titlebar, which a row's is not limited to.
        QTest::mouseClick(&row.lineup, Qt::LeftButton, { }, QPoint(5, 25));
        QVERIFY(row.item(u"a"_s)->isHidden());
        QCOMPARE(row.at(u"b"_s).x(), title + 1);
        QCOMPARE(row.lineup.naturalLength(30), title + 32);
    }

    void aLongerNameMovesWhatFollows()
    {
        Row row({ u"a"_s, u"b"_s });
        row.lineup.setTitlebar(u"a"_s, true);
        row.config.setName(u"a"_s, u"a longer name"_s);
        row.lineup.retitle(u"a"_s);
        QCOMPARE(row.at(u"a"_s).x(), titleLength(u"a longer name"_s) + 1);
    }

    void shortOfRoomItemsShrinkAndThenAreCutOff_data()
    {
        QTest::addColumn<int>("width");
        QTest::addColumn<int>("first");
        QTest::addColumn<QStringList>("cut");
        QTest::newRow("shrunk") << 50 << 23 << QStringList { };
        QTest::newRow("cut off") << 40 << 20 << QStringList { u"b"_s };
    }

    void shortOfRoomItemsShrinkAndThenAreCutOff()
    {
        QFETCH(int, width);
        QFETCH(int, first);
        QFETCH(QStringList, cut);
        const Row row({ u"a"_s, u"b"_s }, width);
        QCOMPARE(row.at(u"a"_s).width(), first);
        QCOMPARE(row.lineup.cutOff(), cut);
    }

    void aGroupIsARowAfterItsTitlebar()
    {
        const Row row({ u"group"_s, u"c"_s }, 400, grouped());
        const int title = titleLength(u"Group"_s);
        QCOMPARE(row.at(u"group"_s), QRect(title, 0, 64, 30));
        QCOMPARE(row.at(u"a"_s), QRect(title + 1, 1, 30, 28));
        QCOMPARE(row.at(u"b"_s), QRect(title + 33, 1, 30, 28));
        QCOMPARE(row.at(u"c"_s).x(), title + 65);
    }

    void anItemLeavesARowAsAColumn_data()
    {
        QTest::addColumn<QString>("id");
        QTest::addColumn<int>("width");
        QTest::newRow("as wide as it was") << u"a"_s << 30;
        QTest::newRow("no wider than a side shelf") << u"wide"_s << 160;
    }

    void anItemLeavesARowAsAColumn()
    {
        QFETCH(QString, id);
        QFETCH(int, width);
        Row row({ id });
        row.lineup.popOut(id);
        Item* item = row.item(id);
        QVERIFY(item->window() != &row.lineup);
        QCOMPARE(item->size(), QSize(width, 40));
        QCOMPARE(item->side, Qt::RightEdge);
        row.lineup.setSide(Qt::TopEdge);
        QCOMPARE(item->side, Qt::RightEdge);
        row.lineup.setSide(Qt::LeftEdge);
        QCOMPARE(item->side, Qt::LeftEdge);
        row.lineup.setSide(Qt::TopEdge);
        row.lineup.dock(id);
        QCOMPARE(item->window(), &row.lineup);
        QCOMPARE(item->side, Qt::TopEdge);
        QCOMPARE(item->height(), 28);
    }

    void aGroupLeavesARowAsAColumn()
    {
        Row row({ u"group"_s }, 400, grouped());
        row.lineup.popOut(u"group"_s);
        const QWidget* a = row.lineup.holder(u"a"_s).widget(u"a"_s);
        const QWidget* b = row.lineup.holder(u"b"_s).widget(u"b"_s);
        const QWidget* window = a->window();
        QVERIFY(window != &row.lineup);
        QCOMPARE(window->height(), 84 + 8);
        QCOMPARE(a->mapTo(window, QPoint()).x(), b->mapTo(window, QPoint()).x());
        QCOMPARE(b->mapTo(window, QPoint()).y() - a->mapTo(window, QPoint()).y(), 42);
        row.lineup.dock(u"group"_s);
        QCOMPARE(row.at(u"b"_s).y(), row.at(u"a"_s).y());
    }

    // The clock's type fits side shelves alone.
    void anItemThatDoesNotFitHasNoWidgetUntilItDoes_data()
    {
        QTest::addColumn<QStringList>("order");
        QTest::newRow("on the shelf") << QStringList { u"clock"_s, u"a"_s };
        QTest::newRow("in a group") << QStringList { u"group"_s };
    }

    void anItemThatDoesNotFitHasNoWidgetUntilItDoes()
    {
        QFETCH(QStringList, order);
        Config config;
        config.setGroupItems(u"group"_s, { u"clock"_s, u"a"_s });
        Row row(order, 400, config, { buildPluginDirectory() });
        const QStringList keys = row.lineup.keys();
        const auto clock = [&row] { return row.lineup.holder(u"clock"_s).widget(u"clock"_s); };
        QVERIFY(!clock());
        QSignalSpy changed(&row.lineup, &Lineup::widgetsChanged);
        row.lineup.setSide(Qt::RightEdge);
        QVERIFY(clock());
        QCOMPARE(changed.count(), 1);
        row.lineup.setSide(Qt::LeftEdge);
        QCOMPARE(changed.count(), 1);
        row.lineup.setSide(Qt::TopEdge);
        QVERIFY(!clock());
        QCOMPARE(changed.count(), 2);
        QCOMPARE(row.lineup.keys(), keys);
    }

    void aWindowOfAnItemThatNoLongerFitsCloses()
    {
        Row row({ }, 400, { }, { buildPluginDirectory() });
        row.lineup.setSide(Qt::RightEdge);
        row.lineup.arrange({ u"clock"_s }, { u"clock"_s });
        const QPointer<QWidget> window = row.lineup.widget(u"clock"_s)->window();
        row.lineup.setSide(Qt::BottomEdge);
        QVERIFY(!window);
        QVERIFY(row.lineup.poppedOut().isEmpty());
    }

    void aRowsWindowOpensOnTheDesktopsSide_data()
    {
        QTest::addColumn<Qt::Edge>("side");
        QTest::addColumn<int>("y");
        // Above a shelf at 300 and below it, 8 px clear; the window is 48 tall.
        QTest::newRow("bottom") << Qt::BottomEdge << 300 - 8 - 48;
        QTest::newRow("top") << Qt::TopEdge << 300 + 30 + 8;
    }

    void aRowsWindowOpensOnTheDesktopsSide()
    {
        QFETCH(Qt::Edge, side);
        QFETCH(int, y);
        Row row({ u"a"_s, u"b"_s });
        row.lineup.setSide(side);
        row.lineup.setGeometry(0, 300, 400, 30);
        row.lineup.show();
        row.lineup.popOut(u"b"_s);
        QCOMPARE(row.item(u"b"_s)->window()->pos(), QPoint(33, y));
    }
};

QTEST_MAIN(LineupTest)
#include "lineup_test.moc"
