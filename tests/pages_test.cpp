#include "windows/pages.h"

#include <QTest>

#include <vector>

Q_DECLARE_METATYPE(PageGrid)

namespace {

const QSize screen(1600, 900);

Client client(quint32 window, const QRect& geometry, quint32 desktop = 0)
{
    Client client;
    client.window = window;
    client.geometry = geometry;
    client.desktop = desktop;
    return client;
}

// Three windows on the middle page of a 3x3 desktop, the last sticky; the screen on that page.
World middlePage()
{
    World world;
    world.page = screen;
    world.grid = { 3, 3 };
    world.viewport = { 1600, 900 };
    world.windows = { { { 1700, 1000, 400, 300 }, false, 1 }, { { 2200, 1200, 300, 300 }, true, 2 },
        { { 1650, 950, 100, 100 }, false, 3 } };
    return world;
}

void moveWindow(World& world, quint32 window, QPoint by)
{
    std::ranges::find(world.windows, window, &WorldWindow::window)->area.translate(by);
}

QList<QRect> areas(const std::vector<WorldWindow>& windows)
{
    QList<QRect> areas;
    for (const WorldWindow& window : windows)
        areas.append(window.area);
    return areas;
}

} // namespace

class PagesTest : public QObject {
    Q_OBJECT

private slots:
    void grid_data()
    {
        QTest::addColumn<QSize>("desktop");
        QTest::addColumn<QSize>("page");
        QTest::addColumn<PageGrid>("grid");
        // fvwm's DesktopSize 3x3 on a 1600x900 screen.
        QTest::newRow("three by three") << QSize(4800, 2700) << screen << PageGrid { 3, 3 };
        QTest::newRow("one page") << screen << screen << PageGrid { 1, 1 };
        QTest::newRow("wide") << QSize(6400, 900) << screen << PageGrid { 4, 1 };
        QTest::newRow("unset") << QSize() << screen << PageGrid { 1, 1 };
        QTest::newRow("smaller than a page") << QSize(800, 450) << screen << PageGrid { 1, 1 };
        QTest::newRow("no screen") << QSize(4800, 2700) << QSize() << PageGrid { 1, 1 };
    }

    void grid()
    {
        QFETCH(QSize, desktop);
        QFETCH(QSize, page);
        QFETCH(PageGrid, grid);
        QCOMPARE(pageGrid(desktop, page), grid);
    }

    void pageOfArea_data()
    {
        QTest::addColumn<QRect>("area");
        QTest::addColumn<QPoint>("page");
        QTest::newRow("origin") << QRect(0, 0, 1600, 900) << QPoint(0, 0);
        QTest::newRow("a page") << QRect(1600, 900, 1600, 900) << QPoint(1, 1);
        QTest::newRow("last") << QRect(3200, 1800, 1600, 900) << QPoint(2, 2);
        QTest::newRow("window") << QRect(1700, 100, 300, 200) << QPoint(1, 0);
        QTest::newRow("scrolled less than half") << QRect(500, 0, 1600, 900) << QPoint(0, 0);
        QTest::newRow("scrolled more than half") << QRect(900, 500, 1600, 900) << QPoint(1, 1);
        QTest::newRow("above and left") << QRect(-300, -300, 200, 100) << QPoint(0, 0);
        QTest::newRow("below and right") << QRect(9000, 9000, 200, 100) << QPoint(2, 2);
    }

    void pageOfArea()
    {
        QFETCH(QRect, area);
        QFETCH(QPoint, page);
        QCOMPARE(pageOf(area, screen, { 3, 3 }), page);
    }

    void windowsRiseInStackingOrder()
    {
        const std::vector<Client> clients { client(1, { 0, 0, 10, 10 }),
            client(2, { 20, 0, 10, 10 }), client(3, { 40, 0, 10, 10 }),
            client(4, { 60, 0, 10, 10 }) };
        // Window 4 is not stacked, so it lies below.
        const std::vector<quint32> stacking { 3, 1, 2 };
        QCOMPARE(areas(worldWindows(clients, stacking, 0, { })),
            (QList<QRect> {
                { 60, 0, 10, 10 }, { 40, 0, 10, 10 }, { 0, 0, 10, 10 }, { 20, 0, 10, 10 } }));
        QCOMPARE(areas(worldWindows(clients, { }, 0, { })).size(), 4);
        QCOMPARE(areas(worldWindows(clients, { }, 0, { })).first(), QRect(0, 0, 10, 10));
    }

    void stackedWindowsOutsideTheListAreLeftOut()
    {
        const std::vector<Client> clients { client(1, { 0, 0, 10, 10 }) };
        const std::vector<quint32> stacking { 9, 1 };
        QCOMPARE(worldWindows(clients, stacking, 0, { }).size(), 1u);
    }

    void onlyTheDeskInView()
    {
        Client minimized = client(3, { 0, 0, 10, 10 });
        minimized.minimized = true;
        Client skipping = client(4, { 0, 0, 10, 10 });
        skipping.skipTaskbar = true;
        const std::vector<Client> clients { client(1, { 1, 0, 10, 10 }, 0),
            client(2, { 2, 0, 10, 10 }, 1), minimized, skipping,
            client(5, { 5, 0, 10, 10 }, allDesktops) };
        QCOMPARE(areas(worldWindows(clients, { }, 0, { })),
            (QList<QRect> { { 1, 0, 10, 10 }, { 5, 0, 10, 10 } }));
        QCOMPARE(areas(worldWindows(clients, { }, 1, { })),
            (QList<QRect> { { 2, 0, 10, 10 }, { 5, 0, 10, 10 } }));
    }

    // A window's own coordinates are the screen's; the desktop's lie a viewport further on.
    void areasAreInTheDesktop()
    {
        const std::vector<Client> clients { client(1, { 100, 50, 300, 200 }) };
        QCOMPARE(areas(worldWindows(clients, { }, 0, { 1600, 900 })),
            (QList<QRect> { { 1700, 950, 300, 200 } }));
    }

    void windowsKeepTheirId()
    {
        const std::vector<Client> clients { client(7, { 0, 0, 10, 10 }),
            client(9, { 0, 0, 10, 10 }) };
        const std::vector<quint32> stacking { 9, 7 };
        const std::vector<WorldWindow> windows = worldWindows(clients, stacking, 0, { });
        QCOMPARE(windows[0].window, 9u);
        QCOMPARE(windows[1].window, 7u);
    }

    void focusIsKept()
    {
        Client focused = client(1, { 0, 0, 10, 10 });
        focused.focused = true;
        const std::vector<Client> clients { focused, client(2, { 0, 0, 10, 10 }) };
        const std::vector<WorldWindow> windows = worldWindows(clients, { }, 0, { });
        QVERIFY(windows[0].focused);
        QVERIFY(!windows[1].focused);
    }

    // fvwm has moved the windows a page left and not yet written the viewport.
    void pageSwitchAwaitsTheViewport()
    {
        World next = middlePage();
        moveWindow(next, 1, { -1600, 0 });
        moveWindow(next, 2, { -1600, 0 });
        QVERIFY(awaitsViewport(middlePage(), next));
    }

    void pageSwitchWithItsViewportIsShown()
    {
        World next = middlePage();
        next.viewport = { 3200, 900 };
        moveWindow(next, 3, { 1600, 0 });
        QVERIFY(!awaitsViewport(middlePage(), next));
    }

    void oneWindowMovedIsShown()
    {
        World next = middlePage();
        moveWindow(next, 1, { -1600, 0 });
        QVERIFY(!awaitsViewport(middlePage(), next));
    }

    void windowsMovedApartAreShown()
    {
        World next = middlePage();
        moveWindow(next, 1, { -1600, 0 });
        moveWindow(next, 2, { -1600, 10 });
        QVERIFY(!awaitsViewport(middlePage(), next));
    }

    void resizedWindowIsShown()
    {
        World next = middlePage();
        moveWindow(next, 1, { -1600, 0 });
        moveWindow(next, 2, { -1600, 0 });
        next.windows[2].area.setWidth(50);
        QVERIFY(!awaitsViewport(middlePage(), next));
    }

    void focusAndNewWindowsDoNotMatter()
    {
        World next = middlePage();
        moveWindow(next, 1, { -1600, 0 });
        moveWindow(next, 2, { -1600, 0 });
        next.windows[0].focused = true;
        next.windows[1].focused = false;
        next.windows.push_back({ { 0, 0, 10, 10 }, false, 4 });
        QVERIFY(awaitsViewport(middlePage(), next));
        QVERIFY(!awaitsViewport(middlePage(), middlePage()));
    }
};

QTEST_GUILESS_MAIN(PagesTest)
#include "pages_test.moc"
