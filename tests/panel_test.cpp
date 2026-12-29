#include "paint/bevel.h"
#include "paint/font.h"
#include "palette/palette.h"
#include "panel/config.h"
#include "panel/group.h"
#include "panel/layout.h"
#include "panel/lineup.h"
#include "panel/panel.h"
#include "panel/render.h"
#include "plugindir.h"
#include "widgets/catalog.h"
#include "widgets/shelfwidget.h"

#include <QContextMenuEvent>
#include <QMenu>
#include <QMouseEvent>
#include <QPointer>
#include <QSignalSpy>
#include <QTest>
#include <QToolTip>

#include <algorithm>
#include <optional>

using namespace Qt::StringLiterals;

namespace {

class Counting : public ShelfWidget {
public:
    using ShelfWidget::ShelfWidget;

    QString id() const override { return u"counting"_s; }
    int heightForWidth(int) const override { return 10; }
    void paletteChanged() override { ++changed; }
    void paletteSettled() override { ++settled; }

    int changed = 0;
    int settled = 0;
};

class Tall : public ShelfWidget {
public:
    using ShelfWidget::ShelfWidget;

    QString id() const override { return u"tall"_s; }
    int heightForWidth(int) const override { return 40; }
};

class Spare : public Tall {
public:
    using Tall::Tall;

    bool wantsSpare() const override { return true; }
};

ShelfWidget* tall(const QString&, QWidget* parent) { return new Tall(parent); }

// Where `widget` starts down the panel.
int top(const QWidget* widget, const Panel& panel) { return widget->mapTo(&panel, QPoint()).y(); }

void enter(QWidget& widget)
{
    QEnterEvent event({ }, { }, { });
    QCoreApplication::sendEvent(&widget, &event);
}

void leave(QWidget& widget)
{
    QEvent event(QEvent::Leave);
    QCoreApplication::sendEvent(&widget, &event);
}

// The entry `text` of the menu that a right click on `at` opens, or null. That menu is closed.
QAction* menuItem(QWidget& at, Panel& panel, const QString& text)
{
    QContextMenuEvent event(QContextMenuEvent::Mouse, { }, { });
    QCoreApplication::sendEvent(&at, &event);
    QMenu* menu = panel.findChildren<QMenu*>().last();
    const QList<QAction*> actions = menu->actions();
    menu->hide();
    const auto found = std::ranges::find(actions, text, &QAction::text);
    return found == actions.end() ? nullptr : *found;
}

// The config of a group "group" holding a and b.
Config grouped()
{
    Config config;
    config.setGroupItems(u"group"_s, { u"a"_s, u"b"_s });
    return config;
}

} // namespace

class PanelTest : public QObject {
    Q_OBJECT

private slots:
    void initTestCase() { paint::addFonts(); }

    void matchesGolden()
    {
        const std::optional<Palette> palette = loadPalette(QFINDTESTDATA("golden/palette.ini"));
        QVERIFY(palette);
        const QImage golden
            = QImage(QFINDTESTDATA("golden/panel.png")).convertToFormat(QImage::Format_RGB32);
        const Catalog catalog({ buildPluginDirectory() });
        const QImage panel
            = renderPanel(*palette, Config(), catalog).convertToFormat(QImage::Format_RGB32);
        if (panel != golden)
            panel.save("actual-panel.png");
        QVERIFY2(panel == golden, "differs from golden/panel.png, see actual-panel.png");
    }

    void matchesBottomGolden()
    {
        const std::optional<Palette> palette = loadPalette(QFINDTESTDATA("golden/palette.ini"));
        QVERIFY(palette);
        const QImage golden
            = QImage(QFINDTESTDATA("golden/bottom.png")).convertToFormat(QImage::Format_RGB32);
        const Catalog catalog({ buildPluginDirectory() });
        Config config;
        config.shelves = { { Qt::BottomEdge,
            { .height = 58, .items = { u"clock"_s, u"tasks"_s, u"separator"_s, u"sound"_s } } } };
        const QImage panel
            = renderPanel(*palette, config, catalog).convertToFormat(QImage::Format_RGB32);
        if (panel != golden)
            panel.save("actual-bottom.png");
        QVERIFY2(panel == golden, "differs from golden/bottom.png, see actual-bottom.png");
    }

    void theBottomShelfsRidgeDragsUp()
    {
        const Palette palette;
        const Catalog none(QStringList { });
        Config config;
        Panel panel(palette, none, config, tall);
        panel.setSide(Qt::BottomEdge);
        panel.setThickness(32);
        panel.setStandardIncrements(false);
        panel.show();
        QSignalSpy dragged(&panel, &Panel::thicknessDragged);
        const auto mouse = [&panel](QEvent::Type type, QPoint global) {
            QMouseEvent event(type, QPointF(10, 2), QPointF(global), Qt::LeftButton, Qt::LeftButton,
                Qt::NoModifier);
            QCoreApplication::sendEvent(&panel, &event);
        };
        mouse(QEvent::MouseButtonPress, { 10, 500 });
        mouse(QEvent::MouseMove, { 40, 470 });
        QCOMPARE(panel.height(), 62);
        mouse(QEvent::MouseMove, { 40, 100 });
        QCOMPARE(panel.height(), 136);
        mouse(QEvent::MouseButtonRelease, { 40, 100 });
        QCOMPARE(dragged.count(), 1);
        QCOMPARE(panel.openThickness(), 136);

        panel.setStandardIncrements(true);
        panel.setThickness(40);
        QCOMPARE(panel.height(), 40);
        mouse(QEvent::MouseButtonPress, { 10, 500 });
        mouse(QEvent::MouseMove, { 10, 481 });
        QCOMPARE(panel.height(), 58);
        mouse(QEvent::MouseButtonRelease, { 10, 481 });
        QCOMPARE(panel.openThickness(), 58);

        // Down to the edge it closes to its ridge, which pulls it open again. The thickness is the
        // one before the drag, not the least that it passed on the way.
        const auto* lineup = panel.findChild<Lineup*>();
        mouse(QEvent::MouseButtonPress, { 10, 500 });
        mouse(QEvent::MouseMove, { 10, 555 });
        QCOMPARE(panel.height(), closedThickness);
        QCOMPARE(lineup->geometry(), QRect(0, 6, panel.width(), 52));
        mouse(QEvent::MouseButtonRelease, { 10, 555 });
        QVERIFY(!panel.isOpen());
        QCOMPARE(panel.openThickness(), 58);
        mouse(QEvent::MouseButtonPress, { 10, 555 });
        mouse(QEvent::MouseMove, { 10, 530 });
        QCOMPARE(panel.height(), 32);
        QCOMPARE(lineup->geometry(), QRect(0, 6, panel.width(), 26));
        mouse(QEvent::MouseButtonRelease, { 10, 530 });
        QVERIFY(panel.isOpen());
        QCOMPARE(panel.openThickness(), 32);
        QCOMPARE(dragged.count(), 4);
    }

    void aClickOnTheRidgeClosesAndOpensTheShelf()
    {
        const Palette palette;
        const Catalog none(QStringList { });
        Config config;
        Panel panel(palette, none, config, tall);
        panel.setSide(Qt::LeftEdge);
        panel.setThickness(200);
        panel.show();
        QTest::mouseClick(&panel, Qt::LeftButton, { }, QPoint(100, 50));
        QVERIFY(panel.isOpen());
        QTest::mouseClick(&panel, Qt::LeftButton, { }, QPoint(197, 50));
        QCOMPARE(panel.width(), closedThickness);
        QCOMPARE(panel.thickness(), closedThickness);
        QTest::mouseClick(&panel, Qt::LeftButton, { }, QPoint(3, 50));
        QCOMPARE(panel.width(), 200);
    }

    void aHiddenShelfComesOutOverTheWindowsUnderThePointer()
    {
        const Palette palette;
        const Catalog none(QStringList { });
        Config config;
        Panel panel(palette, none, config, tall);
        panel.setThickness(200);
        panel.setOpen(false);
        panel.show();
        enter(panel);
        QTest::qWait(200);
        QCOMPARE(panel.width(), closedThickness);

        panel.setAutoHide(true);
        QCOMPARE(panel.width(), closedThickness);
        QSignalSpy room(&panel, &Panel::thicknessChanged);
        enter(panel);
        QTRY_COMPARE(panel.width(), 200);
        QCOMPARE(panel.thickness(), closedThickness);
        // Gone and back in time, it stays.
        leave(panel);
        QTest::qWait(100);
        enter(panel);
        QTest::qWait(500);
        QCOMPARE(panel.width(), 200);
        leave(panel);
        QTRY_COMPARE(panel.width(), closedThickness);
        QCOMPARE(room.count(), 0);
    }

    void aShelfOutOverTheWindowsStaysForItsMenu()
    {
        const Palette palette;
        const Catalog none(QStringList { });
        Config config;
        Panel panel(palette, none, config, tall);
        panel.setThickness(200);
        panel.setAutoHide(true);
        QCOMPARE(panel.width(), closedThickness);
        panel.show();
        enter(panel);
        QTRY_COMPARE(panel.width(), 200);
        QMenu menu(&panel);
        menu.addAction(u"a"_s);
        menu.popup({ });
        leave(panel);
        QTest::qWait(700);
        QCOMPARE(panel.width(), 200);
        menu.close();
        QTRY_COMPARE(panel.width(), closedThickness);
    }

    void theMenuHidesAnOpenShelfOncePointerAndMenuAreGone()
    {
        const Palette palette;
        const Catalog none(QStringList { });
        Config config;
        Panel panel(palette, none, config, tall);
        panel.arrange({ u"a"_s, u"b"_s }, { u"b"_s });
        panel.setThickness(200);
        panel.show();
        QCOMPARE(menuItem(*panel.widget(u"b"_s), panel, u"Auto Hide"_s), nullptr);
        const auto autoHide = [&panel](QWidget& at) { return menuItem(at, panel, u"Auto Hide"_s); };
        QAction* off = autoHide(*panel.widget(u"a"_s));
        QVERIFY(off && !off->isChecked());
        off->trigger();
        // The windows have its room at once, and it goes after the pointer.
        QCOMPARE(panel.thickness(), closedThickness);
        QCOMPARE(panel.width(), 200);
        enter(panel);
        QTest::qWait(500);
        QCOMPARE(panel.width(), 200);
        leave(panel);
        QTRY_COMPARE(panel.width(), closedThickness);

        QAction* on = autoHide(panel);
        QVERIFY(on && on->isChecked());
        on->trigger();
        QVERIFY(panel.isOpen());
        // Closed by hand, it stays closed.
        panel.toggle();
        QVERIFY(!autoHide(panel)->isChecked());
        enter(panel);
        QTest::qWait(200);
        QCOMPARE(panel.width(), closedThickness);
    }

    void theRidgeOfAShelfOutOverTheWindows()
    {
        const Palette palette;
        const Catalog none(QStringList { });
        Config config;
        Panel panel(palette, none, config, tall);
        panel.setSide(Qt::LeftEdge);
        panel.setStandardIncrements(false);
        panel.setThickness(200);
        panel.setAutoHide(true);
        QCOMPARE(panel.width(), closedThickness);
        panel.show();
        enter(panel);
        QTRY_COMPARE(panel.width(), 200);
        // A drag gives it another thickness and leaves it closed.
        QTest::mousePress(&panel, Qt::LeftButton, { }, QPoint(197, 50));
        QTest::mouseMove(&panel, QPoint(247, 50));
        QTest::mouseRelease(&panel, Qt::LeftButton, { }, QPoint(247, 50));
        QCOMPARE(panel.width(), 250);
        QCOMPARE(panel.openThickness(), 250);
        QVERIFY(!panel.isOpen());
        // A click keeps it, and the next hides it again.
        QVERIFY(panel.autoHides());
        QTest::mouseClick(&panel, Qt::LeftButton, { }, QPoint(247, 50));
        QVERIFY(panel.isOpen() && !panel.autoHides());
        QCOMPARE(panel.thickness(), 250);
        leave(panel);
        QTest::qWait(500);
        QCOMPARE(panel.width(), 250);
        QTest::mouseClick(&panel, Qt::LeftButton, { }, QPoint(247, 50));
        QCOMPARE(panel.width(), closedThickness);
        QVERIFY(panel.autoHides());
    }

    void paletteSettlesOnce()
    {
        const Palette palette;
        Counting* counting = nullptr;
        const Catalog none(QStringList { });
        Config config;
        Panel panel(palette, none, config, [&counting](const QString&, QWidget* parent) {
            counting = new Counting(parent);
            return counting;
        });
        panel.arrange({ u"counting"_s }, { });
        QVERIFY(counting);
        for (int i = 0; i < 10; ++i)
            panel.paletteChanged();
        QCOMPARE(counting->changed, 10);
        QCOMPARE(counting->settled, 0);
        QTRY_COMPARE(counting->settled, 1);
        QTest::qWait(500);
        QCOMPARE(counting->settled, 1);
    }

    // The shelf takes no focus, and Qt keeps tooltips to the active window.
    void widgetsHaveTooltips()
    {
        const Palette palette;
        const Catalog catalog({ });
        Config config;
        Panel panel(palette, catalog, config, tall);
        panel.arrange({ u"a"_s }, { });
        panel.show();
        QWidget active;
        active.show();
        active.activateWindow();
        QVERIFY(QTest::qWaitForWindowActive(&active));
        panel.widget(u"a"_s)->setToolTip(u"help"_s);
        QTest::mouseMove(panel.widget(u"a"_s));
        QTRY_COMPARE(QToolTip::text(), u"help"_s);
    }

    void widgetsLearnTheShelfsSide()
    {
        const Palette palette;
        const Catalog none(QStringList { });
        Config config;
        Panel panel(palette, none, config,
            [](const QString&, QWidget* parent) { return new Tall(parent); });
        panel.setSide(Qt::LeftEdge);
        panel.arrange({ u"a"_s }, { });
        const ShelfWidget* a = panel.widget(u"a"_s);
        QCOMPARE(a->side(), Qt::LeftEdge);
        panel.setSide(Qt::RightEdge);
        QCOMPARE(a->side(), Qt::RightEdge);
    }

    void widgetsLearnTheWorkspacesFont()
    {
        const Palette palette;
        const Catalog none(QStringList { });
        Config config;
        Panel panel(palette, none, config,
            [](const QString&, QWidget* parent) { return new Tall(parent); });
        const paint::FontChoice fixed = paint::fixedChoice();
        panel.setWorkspaceFont(fixed);
        panel.arrange({ u"a"_s, u"b"_s }, { u"b"_s });
        QCOMPARE(panel.widget(u"a"_s)->workspaceFont(), fixed);
        QCOMPARE(panel.widget(u"b"_s)->workspaceFont(), fixed);
        const paint::FontChoice big { fixed.family, fixed.style, fixed.quality, 14 };
        panel.setWorkspaceFont(big);
        QCOMPARE(panel.widget(u"a"_s)->workspaceFont(), big);
        QCOMPARE(panel.widget(u"b"_s)->workspaceFont(), big);
    }

    void putAndRemoveArrange()
    {
        const Palette palette;
        const Catalog none(QStringList { });
        Config config;
        Panel panel(palette, none, config,
            [](const QString&, QWidget* parent) { return new Tall(parent); });
        panel.arrange({ u"a"_s, u"b"_s }, { });
        QSignalSpy arranged(&panel, &Panel::arranged);
        panel.put(u"c"_s, u"a"_s);
        QCOMPARE(arranged.count(), 1);
        QCOMPARE(panel.order(), (QStringList { u"c"_s, u"a"_s, u"b"_s }));
        panel.put(u"b"_s, u"c"_s);
        QCOMPARE(arranged.count(), 2);
        panel.remove(u"c"_s);
        QCOMPARE(arranged.count(), 3);
        QCOMPARE(panel.order(), (QStringList { u"b"_s, u"a"_s }));
    }

    void cutOffIsWhatTheLayoutRunsPast()
    {
        const Palette palette;
        const Catalog none(QStringList { });
        Config config;
        Panel panel(palette, none, config,
            [](const QString&, QWidget* parent) { return new Tall(parent); });
        QSignalSpy changed(&panel, &Panel::cutOffChanged);
        // Qt holds a hidden window's resize events until it is shown.
        panel.show();
        panel.resize(200, 100);
        panel.arrange({ u"a"_s, u"b"_s, u"c"_s }, { });
        QCOMPARE(panel.cutOff(), (QStringList { u"c"_s }));
        QCOMPARE(changed.count(), 1);
        panel.put(u"c"_s, u"a"_s);
        QCOMPARE(panel.cutOff(), (QStringList { u"b"_s }));
        QCOMPARE(changed.count(), 2);
        panel.put(u"a"_s, u"c"_s);
        QCOMPARE(changed.count(), 2);
        panel.remove(u"a"_s);
        QVERIFY(panel.cutOff().isEmpty());
        QCOMPARE(changed.count(), 3);
    }

    void paddingSurroundsOnlyTheDockedWidget()
    {
        const Palette palette;
        const Catalog none(QStringList { });
        Config config;
        Panel panel(palette, none, config,
            [](const QString&, QWidget* parent) { return new Tall(parent); });
        panel.show();
        panel.resize(200, 200);
        panel.arrange({ u"a"_s, u"b"_s }, { });
        panel.setPadding(u"a"_s, 6);
        QCOMPARE(panel.widget(u"a"_s)->geometry().y(), 7);
        QCOMPARE(panel.widget(u"a"_s)->height(), 40);
        QCOMPARE(panel.widget(u"b"_s)->geometry().y(), 55);
        panel.popOut(u"a"_s);
        QCOMPARE(panel.widget(u"a"_s)->height(), 40);
        QCOMPARE(panel.widget(u"a"_s)->window()->height(), 48);
        panel.dock(u"a"_s);
        QCOMPARE(panel.widget(u"a"_s)->geometry().y(), 7);
        QCOMPARE(panel.widget(u"b"_s)->geometry().y(), 55);
    }

    void aTitlebarAddsARowAboveTheBoxAndCollapsesTheItem()
    {
        const Palette palette;
        const Catalog none(QStringList { });
        Config config;
        Panel panel(palette, none, config,
            [](const QString&, QWidget* parent) { return new Tall(parent); });
        panel.show();
        panel.resize(200, 200);
        panel.arrange({ u"a"_s, u"b"_s }, { });
        panel.setTitlebar(u"a"_s, true);
        QCOMPARE(panel.widget(u"a"_s)->geometry().y(), 20);
        QCOMPARE(panel.widget(u"b"_s)->geometry().y(), 20 + 40 + 1 + 1);
        panel.setCollapsed(u"a"_s, true);
        QVERIFY(panel.widget(u"a"_s)->isHidden());
        QCOMPARE(panel.widget(u"b"_s)->geometry().y(), 19 + 1);
        panel.popOut(u"a"_s);
        QVERIFY(!panel.widget(u"a"_s)->isHidden());
        QCOMPARE(panel.widget(u"a"_s)->height(), 40);
        panel.dock(u"a"_s);
        QVERIFY(panel.widget(u"a"_s)->isHidden());
        panel.setTitlebar(u"a"_s, false);
        QVERIFY(!panel.widget(u"a"_s)->isHidden());
        QCOMPARE(panel.widget(u"a"_s)->geometry().y(), 1);
    }

    void aCollapsedItemIsNeverCutOff()
    {
        const Palette palette;
        const Catalog none(QStringList { });
        Config config;
        Panel panel(palette, none, config,
            [](const QString&, QWidget* parent) { return new Tall(parent); });
        panel.show();
        panel.resize(200, 80);
        panel.arrange({ u"a"_s, u"b"_s }, { });
        panel.setTitlebar(u"a"_s, true);
        panel.setTitlebar(u"b"_s, true);
        QCOMPARE(panel.cutOff(), QStringList { u"b"_s });
        panel.setCollapsed(u"a"_s, true);
        panel.setCollapsed(u"b"_s, true);
        QVERIFY(panel.cutOff().isEmpty());
    }

    void aClickOnATitlebarCollapsesAndOpensTheItem()
    {
        const Palette palette;
        const Catalog none(QStringList { });
        Config config;
        Panel panel(palette, none, config,
            [](const QString&, QWidget* parent) { return new Tall(parent); });
        panel.show();
        panel.resize(200, 200);
        panel.arrange({ u"a"_s }, { });
        panel.setTitlebar(u"a"_s, true);
        auto* lineup = panel.findChild<Lineup*>();
        QSignalSpy spy(&panel, &Panel::collapsedChanged);
        QTest::mouseClick(lineup, Qt::LeftButton, { }, QPoint(10, 5));
        QCOMPARE(spy.count(), 1);
        QCOMPARE(spy.at(0).at(1).toBool(), true);
        QVERIFY(panel.widget(u"a"_s)->isHidden());
        QTest::mouseClick(lineup, Qt::LeftButton, { }, QPoint(10, 5));
        QCOMPARE(spy.at(1).at(1).toBool(), false);
        QVERIFY(!panel.widget(u"a"_s)->isHidden());
        QTest::mouseClick(lineup, Qt::LeftButton, { }, QPoint(10, 30));
        QCOMPARE(spy.count(), 2);
    }

    void aWidgetInAWindowIsNeverCutOff()
    {
        const Palette palette;
        const Catalog none(QStringList { });
        Config config;
        Panel panel(palette, none, config,
            [](const QString&, QWidget* parent) { return new Tall(parent); });
        panel.show();
        panel.resize(200, 100);
        panel.arrange({ u"a"_s, u"b"_s, u"c"_s }, { });
        panel.popOut(u"c"_s);
        QVERIFY(panel.cutOff().isEmpty());
    }

    void aWidgetThatCannotRunIsNeverCutOff()
    {
        const Palette palette;
        const Catalog none(QStringList { });
        Config config;
        Panel panel(palette, none, config, [](const QString& id, QWidget* parent) {
            return id == u"gone"_s ? nullptr : new Tall(parent);
        });
        panel.show();
        panel.resize(200, 100);
        panel.arrange({ u"a"_s, u"gone"_s, u"b"_s, u"c"_s }, { });
        QCOMPARE(panel.cutOff(), (QStringList { u"c"_s }));
    }

    void aWidgetThatCouldNotRunIsMadeOnceItCan()
    {
        const Palette palette;
        const Catalog none(QStringList { });
        Config config;
        bool canRun = false;
        Panel panel(palette, none, config, [&canRun](const QString& id, QWidget* parent) {
            return id == u"new"_s && !canRun ? nullptr : new Tall(parent);
        });
        panel.arrange({ u"a"_s, u"new"_s }, { });
        QVERIFY(!panel.widget(u"new"_s));
        QSignalSpy changed(&panel, &Panel::widgetsChanged);
        canRun = true;
        panel.makeMissing();
        QVERIFY(panel.widget(u"new"_s));
        QCOMPARE(changed.count(), 1);
    }

    void aGroupHoldsItsItemsInAColumnUnderItsTitlebar()
    {
        const Palette palette;
        const Catalog none(QStringList { });
        Config config = grouped();
        Panel panel(palette, none, config, tall);
        panel.show();
        panel.resize(200, 400);
        panel.setSpacing(2);
        panel.arrange({ u"group"_s, u"c"_s }, { });
        ShelfWidget* group = panel.widget(u"group"_s);
        QCOMPARE(group->id(), u"group"_s);
        QVERIFY(!group->wantsBox());
        QCOMPARE(group->heightForWidth(group->width()), 42 + 7 + 42);
        QCOMPARE(top(group, panel), 2 + 19);
        QCOMPARE(top(panel.widget(u"a"_s), panel), 2 + 19 + 1);
        QCOMPARE(top(panel.widget(u"b"_s), panel), 2 + 19 + 42 + 7 + 1);
        QCOMPARE(top(panel.widget(u"c"_s), panel), 2 + 19 + 91 + 7 + 1);
        panel.setSpacing(0);
        QCOMPARE(group->heightForWidth(group->width()), 84);
        QCOMPARE(top(panel.widget(u"c"_s), panel), 19 + 84 + 1);
    }

    void aGroupsTitlebarCanBeOff()
    {
        const Palette palette;
        const Catalog none(QStringList { });
        Config config = grouped();
        config.setTitlebar(u"group"_s, false);
        Panel panel(palette, none, config, tall);
        panel.show();
        panel.resize(200, 400);
        panel.arrange({ u"group"_s }, { });
        QCOMPARE(top(panel.widget(u"a"_s), panel), 1);
    }

    void aClickOnAGroupsTitlebarCollapsesEverythingInIt()
    {
        const Palette palette;
        const Catalog none(QStringList { });
        Config config = grouped();
        Panel panel(palette, none, config, tall);
        panel.show();
        panel.resize(200, 400);
        panel.arrange({ u"group"_s, u"c"_s }, { });
        QSignalSpy spy(&panel, &Panel::collapsedChanged);
        QTest::mouseClick(panel.findChild<Lineup*>(), Qt::LeftButton, { }, QPoint(10, 5));
        QCOMPARE(spy.count(), 1);
        QCOMPARE(spy.at(0).at(0).toString(), u"group"_s);
        QVERIFY(!panel.widget(u"a"_s)->isVisibleTo(&panel));
        QCOMPARE(top(panel.widget(u"c"_s), panel), 19 + 1);
    }

    void callsReachTheItemsInAGroup()
    {
        const Palette palette;
        const Catalog none(QStringList { });
        Config config = grouped();
        config.setGroupItems(u"group"_s, { u"a"_s, u"inner"_s, u"b"_s });
        config.setType(u"inner"_s, groupType.toString());
        Panel panel(palette, none, config, tall);
        panel.show();
        panel.resize(200, 400);
        panel.arrange({ u"group"_s, u"c"_s }, { });
        QCOMPARE(panel.order(), (QStringList { u"group"_s, u"c"_s }));
        QCOMPARE(panel.keys(), (QStringList { u"group"_s, u"a"_s, u"inner"_s, u"b"_s, u"c"_s }));
        QSignalSpy padded(&panel, &Panel::paddingChanged);
        panel.setPadding(u"a"_s, 3);
        QCOMPARE(padded.count(), 1);
        QCOMPARE(top(panel.widget(u"c"_s), panel), 19 + 42 + 6 + 19 + 42 + 1);
        panel.setTitlebar(u"b"_s, true);
        panel.setCollapsed(u"b"_s, true);
        QVERIFY(!panel.widget(u"b"_s)->isVisibleTo(&panel));
        QSignalSpy arranged(&panel, &Panel::arranged);
        panel.put(u"d"_s, u"b"_s);
        QCOMPARE(
            panel.keys(), (QStringList { u"group"_s, u"a"_s, u"inner"_s, u"d"_s, u"b"_s, u"c"_s }));
        panel.put(u"d"_s, { });
        QCOMPARE(
            panel.keys(), (QStringList { u"group"_s, u"a"_s, u"inner"_s, u"b"_s, u"d"_s, u"c"_s }));
        panel.remove(u"a"_s);
        QCOMPARE(arranged.count(), 3);
        QVERIFY(!panel.widget(u"a"_s));
        QCOMPARE(panel.groups(),
            (std::map<QString, QStringList> {
                { u"group"_s, { u"inner"_s, u"b"_s, u"d"_s } }, { u"inner"_s, { } } }));
    }

    void itemsInGroupsPopOutInTheShelfsOrder()
    {
        const Palette palette;
        const Catalog none(QStringList { });
        Config config;
        config.setGroupItems(u"group"_s, { u"a"_s, u"group2"_s });
        config.setType(u"group2"_s, groupType.toString());
        config.setGroupItems(u"group2"_s, { u"b"_s });
        Panel panel(palette, none, config, tall);
        panel.setThickness(200);
        panel.arrange({ u"group"_s, u"c"_s }, { u"c"_s, u"b"_s, u"group"_s });
        QCOMPARE(panel.poppedOut(), (QStringList { u"group"_s, u"b"_s, u"c"_s }));
        QCOMPARE(panel.widget(u"a"_s)->width(), 200 - paint::frameWidth - 2 * paint::boxEdge);
        QCOMPARE(panel.widget(u"b"_s)->width(), panel.widget(u"a"_s)->width());
    }

    void anItemInAGroupOpensItsWindowAsWideAsItsPlace()
    {
        const Palette palette;
        const Catalog none(QStringList { });
        Config config = grouped();
        Panel panel(palette, none, config, tall);
        panel.setThickness(200);
        panel.arrange({ u"group"_s }, { u"b"_s });
        QCOMPARE(panel.poppedOut(), QStringList { u"b"_s });
        QCOMPARE(panel.widget(u"a"_s)->width(), 200 - paint::frameWidth - 2 * paint::boxEdge);
        QCOMPARE(panel.widget(u"b"_s)->width(), panel.widget(u"a"_s)->width());
    }

    void aGroupPopsOutWithEverythingInIt()
    {
        const Palette palette;
        const Catalog none(QStringList { });
        Config config = grouped();
        Panel panel(palette, none, config, tall);
        panel.show();
        panel.resize(200, 400);
        panel.arrange({ u"group"_s, u"c"_s }, { });
        ShelfWidget* group = panel.widget(u"group"_s);
        ShelfWidget* a = panel.widget(u"a"_s);
        panel.popOut(u"group"_s);
        QVERIFY(group->window() != &panel);
        QCOMPARE(a->window(), group->window());
        QVERIFY(a->isVisible());
        QCOMPARE(group->window()->height(), 84 + 8);
        QCOMPARE(top(panel.widget(u"c"_s), panel), 1);
        panel.popOut(u"a"_s);
        QCOMPARE(panel.poppedOut(), (QStringList { u"group"_s, u"a"_s }));
        QVERIFY(a->window() != group->window());
        QCOMPARE(group->window()->height(), 42 + 8);
        panel.dock(u"group"_s);
        QCOMPARE(group->window(), &panel);
        QVERIFY(a->window() != &panel);
        panel.dock(u"a"_s);
        QCOMPARE(a->window(), &panel);
        QVERIFY(panel.poppedOut().isEmpty());
    }

    void removingAGroupTakesEverythingInItAndClearsItsList()
    {
        const Palette palette;
        const Catalog none(QStringList { });
        Config config = grouped();
        Panel panel(palette, none, config, tall);
        panel.show();
        panel.resize(200, 400);
        panel.arrange({ u"group"_s, u"c"_s }, { u"a"_s });
        const QPointer<QWidget> group = panel.widget(u"group"_s);
        const QPointer<QWidget> a = panel.widget(u"a"_s);
        const QPointer<QWidget> window = a->window();
        const QPointer<QWidget> b = panel.widget(u"b"_s);
        QVERIFY(window != &panel);
        panel.remove(u"group"_s);
        QVERIFY(!group && !a && !window && !b);
        QCOMPARE(panel.keys(), QStringList { u"c"_s });
        config.setGroups(panel.groups());
        QVERIFY(config.groupItems(u"group"_s).isEmpty());
    }

    void aRightClickOnAGroupsFaceGivesTheGroupsMenu()
    {
        const Palette palette;
        const Catalog none(QStringList { });
        Config config = grouped();
        Panel panel(palette, none, config, tall);
        panel.show();
        panel.resize(200, 400);
        panel.setSpacing(4);
        panel.arrange({ u"group"_s }, { });
        auto* outer = panel.findChild<Lineup*>();
        Lineup* inner = Group::lineupOf(panel.widget(u"group"_s));
        QObject::disconnect(outer, &Lineup::menuRequested, &panel, nullptr);
        QSignalSpy menu(outer, &Lineup::menuRequested);
        const auto rightClick = [](QWidget* widget, QPoint at) {
            QContextMenuEvent event(QContextMenuEvent::Mouse, at, widget->mapToGlobal(at));
            QApplication::sendEvent(widget, &event);
        };
        rightClick(inner, QPoint(10, 42 + 5));
        QCOMPARE(menu.count(), 1);
        QCOMPARE(menu.at(0).at(0).toString(), u"group"_s);
        rightClick(inner, QPoint(10, 10));
        QCOMPARE(menu.count(), 2);
        QCOMPARE(menu.at(1).at(0).toString(), u"a"_s);
    }

    void aGroupTakesSpareHeightForTheItemsInItThatWantIt()
    {
        const Palette palette;
        const Catalog none(QStringList { });
        Config config = grouped();
        Panel panel(palette, none, config, [](const QString& id, QWidget* parent) {
            return id == u"b"_s ? new Spare(parent) : new Tall(parent);
        });
        panel.show();
        panel.resize(200, 400);
        panel.arrange({ u"group"_s, u"c"_s }, { });
        QVERIFY(panel.widget(u"group"_s)->wantsSpare());
        QCOMPARE(top(panel.widget(u"c"_s), panel), 400 - 41);
        QCOMPARE(panel.widget(u"b"_s)->height(), 400 - 19 - 42 - 42 - 2);
    }

    void theItemsInAGroupLearnTheShelfsSideAndFont()
    {
        const Palette palette;
        const Catalog none(QStringList { });
        Config config = grouped();
        Panel panel(palette, none, config,
            [](const QString&, QWidget* parent) { return new Tall(parent); });
        panel.setSide(Qt::LeftEdge);
        panel.setWorkspaceFont(paint::fixedChoice());
        panel.arrange({ u"group"_s }, { });
        const ShelfWidget* a = panel.widget(u"a"_s);
        QCOMPARE(a->side(), Qt::LeftEdge);
        QCOMPARE(a->workspaceFont(), paint::fixedChoice());
        panel.setSide(Qt::RightEdge);
        QCOMPARE(a->side(), Qt::RightEdge);
    }
};

QTEST_MAIN(PanelTest)
#include "panel_test.moc"
