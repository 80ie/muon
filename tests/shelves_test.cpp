#include "paint/font.h"
#include "palette/palette.h"
#include "panel/configtoml.h"
#include "panel/layout.h"
#include "panel/shelves.h"
#include "plugindir.h"
#include "sdk/itemplugin.h"
#include "sdk/services.h"
#include "widgets/catalog.h"
#include "widgets/itemstore.h"
#include "widgets/shelfwidget.h"

#include <QGuiApplication>
#include <QPointer>
#include <QScreen>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;

namespace {

class Fake : public ShelfWidget {
public:
    Fake(ItemStore& store, QWidget* parent)
        : ShelfWidget(parent)
        , store(store)
    {
    }

    QString id() const override { return u"fake"_s; }
    int heightForWidth(int) const override { return 10; }

    ItemStore& store;
};

// Clock and b on the left; a group of d and e, and f, on the right.
Config two()
{
    Config config;
    config.shelves = { { Qt::LeftEdge, { .items = { u"clock"_s, u"b"_s } } },
        { Qt::RightEdge, { .items = { u"group"_s, u"f"_s } } } };
    config.setGroupItems(u"group"_s, { u"d"_s, u"e"_s });
    return config;
}

struct Fixture {
    explicit Fixture(const Config& config = two())
        : catalog({ buildPluginDirectory() })
        , shelves(palette, catalog, config, dir.filePath(u"config.toml"_s),
              { u"clock"_s, u"tray"_s, u"group"_s }, services,
              [](const QString&, const ItemContext& context) {
                  return new Fake(*context.store, context.parent);
              })
    {
    }

    Panel& left() const { return *shelves.panel(Qt::LeftEdge); }
    Panel& right() const { return *shelves.panel(Qt::RightEdge); }
    Config written() const { return loadConfig(dir.filePath(u"config.toml"_s)).value_or(Config()); }

    QTemporaryDir dir;
    Palette palette;
    Catalog catalog;
    Services services;
    Shelves shelves;
};

// Whether `over`, which stands on the ridge of `under`, and what shows of that one share no pixel
// and leave none bare in the corner between them.
bool meet(const Panel& over, const Panel& under)
{
    const QRegion shown = under.mask().translated(under.pos());
    const QRect corner
        = strip(strip(QGuiApplication::primaryScreen()->geometry(), over.side(), over.thickness()),
            under.side(), under.thickness());
    return !shown.intersects(over.geometry()) && ((shown + over.geometry()) & corner) == corner;
}

} // namespace

class ShelvesTest : public QObject {
    Q_OBJECT

private slots:
    void initTestCase() { paint::addFonts(); }

    void eachShelfHasAPanelWithItsItems()
    {
        const Fixture f;
        QCOMPARE(f.shelves.panels(), (std::vector<Panel*> { &f.left(), &f.right() }));
        QCOMPARE(f.left().side(), Qt::LeftEdge);
        QCOMPARE(f.left().keys(), (QStringList { u"clock"_s, u"b"_s }));
        QCOMPARE(f.right().keys(), (QStringList { u"group"_s, u"d"_s, u"e"_s, u"f"_s }));
    }

    void aChangeOnOneShelfKeepsTheOthers()
    {
        Config config = two();
        config.poppedOut = { u"f"_s };
        Fixture f(config);
        f.left().popOut(u"b"_s);
        QCOMPARE(f.shelves.config().poppedOut, (QStringList { u"b"_s, u"f"_s }));
        f.left().remove(u"clock"_s);
        const Config written = f.written();
        QCOMPARE(written.shelves.at(Qt::LeftEdge).items, QStringList { u"b"_s });
        QCOMPARE(written.shelves.at(Qt::RightEdge).items, (QStringList { u"group"_s, u"f"_s }));
        QCOMPARE(written.groupItems(u"group"_s), (QStringList { u"d"_s, u"e"_s }));
        QCOMPARE(written.poppedOut, (QStringList { u"b"_s, u"f"_s }));
    }

    void loadRemovesAndAddsPanelsAndKeepsThoseThatStay()
    {
        Fixture f;
        f.shelves.show();
        Panel* right = &f.right();
        const QPointer<Panel> left = &f.left();
        QSignalSpy shelves(&f.shelves, &Shelves::shelvesChanged);
        QSignalSpy changed(&f.shelves, &Shelves::changed);
        Config one;
        one.shelves.at(Qt::RightEdge).items = { u"b"_s };
        f.shelves.load(one);
        QCOMPARE(shelves.count(), 1);
        QVERIFY(!left);
        QCOMPARE(f.shelves.panels(), std::vector<Panel*> { right });
        QCOMPARE(right->keys(), QStringList { u"b"_s });
        f.shelves.load(two());
        QCOMPARE(shelves.count(), 2);
        QCOMPARE(&f.right(), right);
        QVERIFY(f.left().isVisible());
        f.shelves.load(two());
        QCOMPARE(shelves.count(), 2);
        QCOMPARE(changed.count(), 0);
    }

    // The windows meet without a pixel shared or bare: the side shelf's covers the end of the
    // bottom one's ridge, which that one's mask leaves out.
    void sideShelvesStandOnABottomOne()
    {
        Config config = two();
        config.shelves[Qt::BottomEdge] = { .height = 58 };
        Fixture f(config);
        const QRect screen = QGuiApplication::primaryScreen()->geometry();
        Panel* bottom = f.shelves.panel(Qt::BottomEdge);
        QCOMPARE(bottom->geometry(), QRect(0, screen.bottom() - 57, screen.width(), 58));
        QCOMPARE(f.left().geometry(), QRect(0, 0, 160, screen.height() - 52));
        QVERIFY(meet(f.left(), *bottom));
        f.left().setThickness(200);
        QVERIFY(meet(f.left(), *bottom));
        bottom->setThickness(84);
        QCOMPARE(f.left().height(), screen.height() - 78);
        QVERIFY(meet(f.left(), *bottom));
        // Closed, the bottom one's ridge runs the full width under them.
        bottom->setOpen(false);
        QCOMPARE(f.left().height(), screen.height() - closedThickness);
        QVERIFY(bottom->mask().isEmpty());
        QVERIFY(f.shelves.remove(Qt::BottomEdge));
        QCOMPARE(f.left().height(), screen.height());
    }

    void withTheCornersSideShelvesHoldABottomOneBetweenThem()
    {
        Config config = two();
        config.shelves[Qt::BottomEdge] = { .height = 58 };
        config.corners = Qt::Vertical;
        Fixture f(config);
        const QRect screen = QGuiApplication::primaryScreen()->geometry();
        Panel* bottom = f.shelves.panel(Qt::BottomEdge);
        QCOMPARE(f.left().geometry(), QRect(0, 0, 160, screen.height()));
        QCOMPARE(bottom->geometry(), QRect(154, screen.bottom() - 57, screen.width() - 308, 58));
        QVERIFY(meet(*bottom, f.left()));
        QVERIFY(meet(*bottom, f.right()));
        bottom->setThickness(84);
        QVERIFY(meet(*bottom, f.left()));
        f.left().setOpen(false);
        QCOMPARE(bottom->x(), closedThickness);
        QVERIFY(f.left().mask().isEmpty());
        f.shelves.setCorners(Qt::Horizontal);
        QCOMPARE(bottom->width(), screen.width());
        QCOMPARE(f.right().height(), screen.height() - 78);
        QVERIFY(meet(f.right(), *bottom));
        QVERIFY(bottom->x() == 0 && f.right().mask().isEmpty());
    }

    void aShelfStartsAsItsAutoHideSaysAndIsThenTheUsers()
    {
        Config config = two();
        config.shelves[Qt::LeftEdge].autoHide = true;
        Fixture f(config);
        QCOMPARE(f.left().width(), closedThickness);
        QVERIFY(f.left().autoHides() && f.right().isOpen());
        f.left().setAutoHide(false);
        f.right().toggle();
        // Another change to the file leaves them as they are.
        config.shelves[Qt::LeftEdge].spacing = 4;
        f.shelves.load(config);
        QVERIFY(f.left().isOpen() && !f.right().isOpen());
        config.shelves[Qt::RightEdge].autoHide = true;
        f.shelves.load(config);
        QVERIFY(f.left().isOpen() && f.right().autoHides());
        config.shelves[Qt::RightEdge].autoHide = false;
        f.shelves.load(config);
        QVERIFY(f.right().isOpen());
    }

    void moveTakesAShelfToAFreeEdge()
    {
        Fixture f;
        Panel* left = &f.left();
        QVERIFY(!f.shelves.move(Qt::LeftEdge, Qt::RightEdge));
        QVERIFY(!f.shelves.move(Qt::TopEdge, Qt::BottomEdge));
        QVERIFY(f.shelves.move(Qt::LeftEdge, Qt::BottomEdge));
        QCOMPARE(f.shelves.panel(Qt::BottomEdge), left);
        QVERIFY(!f.shelves.panel(Qt::LeftEdge));
        QCOMPARE(left->side(), Qt::BottomEdge);
        QCOMPARE(f.shelves.config().shelves.at(Qt::BottomEdge).items,
            (QStringList { u"clock"_s, u"b"_s }));
    }

    void addPutsAnEmptyShelfOnAFreeEdge()
    {
        Fixture f;
        f.shelves.show();
        ShelfWidget* b = f.left().widget(u"b"_s);
        QSignalSpy shelves(&f.shelves, &Shelves::shelvesChanged);
        QSignalSpy changed(&f.shelves, &Shelves::changed);
        QVERIFY(!f.shelves.add(Qt::LeftEdge));
        QVERIFY(f.shelves.add(Qt::TopEdge));
        QCOMPARE(shelves.count(), 1);
        QCOMPARE(changed.count(), 1);
        Panel* top = f.shelves.panel(Qt::TopEdge);
        QVERIFY(top && top->isVisible() && top->keys().isEmpty());
        QCOMPARE(f.shelves.panels().front(), top);
        // The other shelves' widgets are the same ones.
        QCOMPARE(f.left().widget(u"b"_s), b);
        QVERIFY(f.written().shelves.at(Qt::TopEdge).items.isEmpty());
    }

    void removeTakesAShelfAndItsWindowsAndKeepsItsItemsSettings()
    {
        Config config = two();
        config.poppedOut = { u"e"_s, u"b"_s };
        config.setName(u"f"_s, u"Desk"_s);
        Fixture f(config);
        const QPointer<Panel> right = &f.right();
        const QPointer<ShelfWidget> popped = right->widget(u"e"_s);
        QVERIFY(popped);
        QSignalSpy shelves(&f.shelves, &Shelves::shelvesChanged);
        QVERIFY(!f.shelves.remove(Qt::TopEdge));
        QVERIFY(f.shelves.remove(Qt::RightEdge));
        QCOMPARE(shelves.count(), 1);
        QVERIFY(!right && !popped);
        const Config written = f.written();
        QVERIFY(!written.shelves.contains(Qt::RightEdge));
        QCOMPARE(written.poppedOut, QStringList { u"b"_s });
        QCOMPARE(written.name(u"f"_s), u"Desk"_s);
        QVERIFY(f.shelves.config() == written);
        // The only shelf stays.
        QVERIFY(!f.shelves.remove(Qt::LeftEdge));
        QCOMPARE(f.shelves.panels().size(), 1u);
    }

    void moveItemTakesAGroupWithItsItemsAndSettings()
    {
        Config config = two();
        config.poppedOut = { u"e"_s };
        config.setName(u"group"_s, u"Desk"_s);
        config.setTitlebar(u"group"_s, false);
        config.setPadding(u"d"_s, 3);
        Fixture f(config);
        ShelfWidget* b = f.left().widget(u"b"_s);
        ShelfWidget* other = f.right().widget(u"f"_s);
        QVERIFY(f.shelves.moveItem(u"group"_s, Qt::LeftEdge, u"b"_s));
        QCOMPARE(f.left().keys(), (QStringList { u"clock"_s, u"group"_s, u"d"_s, u"e"_s, u"b"_s }));
        QCOMPARE(f.right().keys(), QStringList { u"f"_s });
        QCOMPARE(f.left().poppedOut(), QStringList { u"e"_s });
        QCOMPARE(f.left().widget(u"b"_s), b);
        QCOMPARE(f.right().widget(u"f"_s), other);
        Config expected = config;
        expected.shelves.at(Qt::LeftEdge).items = { u"clock"_s, u"group"_s, u"b"_s };
        expected.shelves.at(Qt::RightEdge).items = { u"f"_s };
        QVERIFY(f.shelves.config() == expected);
        QVERIFY(f.written() == expected);
    }

    void moveItemBringsAnItemToAShelfItFits()
    {
        Config config;
        config.shelves = { { Qt::LeftEdge, { } }, { Qt::BottomEdge, { .items = { u"tray"_s } } } };
        Fixture f(config);
        QVERIFY(!f.shelves.panel(Qt::BottomEdge)->widget(u"tray"_s));
        QVERIFY(f.shelves.moveItem(u"tray"_s, Qt::LeftEdge, { }));
        QVERIFY(f.left().widget(u"tray"_s));
        QVERIFY(f.shelves.config().shelves.at(Qt::BottomEdge).items.isEmpty());
    }

    void moveItemRefusesWhatWouldBeLost()
    {
        Config config;
        config.shelves = { { Qt::LeftEdge, { .items = { u"tray"_s, u"media"_s } } },
            { Qt::RightEdge, { } }, { Qt::BottomEdge, { } } };
        Fixture f(config);
        // Does not fit the other shelf.
        QVERIFY(!f.shelves.moveItem(u"tray"_s, Qt::BottomEdge, { }));
        // Cannot run.
        QVERIFY(!f.shelves.moveItem(u"media"_s, Qt::RightEdge, { }));
        // No shelf there.
        QVERIFY(!f.shelves.moveItem(u"tray"_s, Qt::TopEdge, { }));
        QVERIFY(!f.shelves.moveItem(u"none"_s, Qt::BottomEdge, { }));
        QVERIFY(f.shelves.config() == config);
        QCOMPARE(f.left().keys(), (QStringList { u"tray"_s, u"media"_s }));
    }

    void fittingLeavesOutASingleTypeOnAnyShelf()
    {
        Config config = two();
        Fixture f(config);
        QCOMPARE(
            f.shelves.fitting(Qt::LeftEdge), (QStringList { u"group"_s, u"clock"_s, u"tray"_s }));
        config.shelves.at(Qt::RightEdge).items = { u"tray"_s };
        f.shelves.load(config);
        QCOMPARE(f.shelves.fitting(Qt::LeftEdge), (QStringList { u"group"_s, u"clock"_s }));
    }

    void anItemsSettingReachesTheConfig()
    {
        Fixture f;
        QSignalSpy changed(&f.shelves, &Shelves::changed);
        static_cast<Fake*>(f.left().widget(u"b"_s))->store.set({ { u"key"_s, u"value"_s } });
        QCOMPARE(changed.count(), 1);
        QCOMPARE(f.written().settings(u"b"_s).value(u"key"_s), QVariant(u"value"_s));
    }
};

QTEST_MAIN(ShelvesTest)
#include "shelves_test.moc"
