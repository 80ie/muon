#include "paint/font.h"
#include "palette/palette.h"
#include "widgets/itemstore.h"
#include "widgets/worldview.h"
#include "x11/fvwmpager.h"

#include <QDir>
#include <QFile>
#include <QRegularExpression>
#include <QTemporaryDir>
#include <QTest>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace {

// Three by three pages of 1600x900, the screen on the first, one window as large as a page on
// the first and an unfocused one on the second.
World threeByThree()
{
    World world;
    world.page = QSize(1600, 900);
    world.grid = { 3, 3 };
    world.windows = { { QRect(1600, 0, 1600, 900), false }, { QRect(0, 0, 1600, 900), true } };
    return world;
}

QImage grabPane(const Palette& palette, const World& world)
{
    ItemStore store(u"worldview"_s, { });
    WorldView view(palette, &store, nullptr, nullptr);
    view.setWorld(world);
    view.resize(129, view.heightForWidth(129));
    return view.grab().toImage();
}

} // namespace

class WorldViewTest : public QObject {
    Q_OBJECT

private slots:
    void initTestCase() { paint::addFonts(); }

    void drawsItselfUnlessAskedForThePager()
    {
        const Palette palette;
        ItemStore ownStore(u"worldview"_s, { });
        WorldView own(palette, &ownStore, nullptr, nullptr);
        QVERIFY(!own.wantsBox());
        ItemStore askedStore(u"worldview"_s, { { u"pager"_s, u"true"_s } });
        WorldView pager(palette, &askedStore, nullptr, nullptr);
        QVERIFY(pager.wantsBox());
    }

    void heightFollowsTheGridAndTheWidth()
    {
        const Palette palette;
        ItemStore store(u"worldview"_s, { });
        WorldView view(palette, &store, nullptr, nullptr);
        World world = threeByThree();
        view.setWorld(world);
        QCOMPARE(view.heightForWidth(129), 129);
        world.grid = { 3, 2 };
        view.setWorld(world);
        QCOMPARE(view.heightForWidth(129), 90);
        QCOMPARE(view.heightForWidth(154), 106);
    }

    // The pane as measured on Photon's shelf, pixel by pixel: the raised box, the etch, the
    // outline, the lattice and the cells.
    void paintsPhotonsPane()
    {
        const Palette palette;
        World world = threeByThree();
        world.windows.clear();
        const QImage pane = grabPane(palette, world);
        const auto at = [&pane](int x, int y) { return QColor(pane.pixel(x, y)); };
        QCOMPARE(at(0, 0), QColor(0xf2, 0xf2, 0xf2));
        QCOMPARE(at(128, 0), QColor(0x8e, 0x8e, 0x8e));
        QCOMPARE(at(0, 128), QColor(0x8e, 0x8e, 0x8e));
        QCOMPARE(at(128, 128), QColor(0x8e, 0x8e, 0x8e));
        QCOMPARE(at(1, 1), palette.sunk);
        QCOMPARE(at(3, 3), QColor(0xc4, 0xc4, 0xc4));
        QCOMPARE(at(124, 3), QColor(0xec, 0xec, 0xec));
        QCOMPARE(at(3, 124), QColor(0xec, 0xec, 0xec));
        QCOMPARE(at(4, 4), palette.outline);
        QCOMPARE(at(123, 123), palette.outline);
        QCOMPARE(at(5, 5), palette.lattice);
        QCOMPARE(at(122, 122), palette.lattice);
        QCOMPARE(at(44, 20), palette.lattice);
        QCOMPARE(at(83, 20), palette.lattice);
        QCOMPARE(at(45, 6), palette.desk);
        QCOMPARE(at(121, 121), palette.desk);
        // The current page's cell: outlined, then filled.
        QCOMPARE(at(6, 6), palette.outline);
        QCOMPARE(at(43, 43), palette.outline);
        QCOMPARE(at(6, 25), palette.outline);
        QCOMPARE(at(7, 25), palette.currentDesk);
        QCOMPARE(at(42, 42), palette.currentDesk);
    }

    // A focused window as large as a page: border, rim, title row, body. The same, unfocused, on
    // the second page: each color faded a quarter into the desk, the border half.
    void paintsWindows()
    {
        const Palette palette;
        const QImage pane = grabPane(palette, threeByThree());
        const auto at = [&pane](int x, int y) { return QColor(pane.pixel(x, y)); };
        QCOMPARE(at(7, 7), palette.outline);
        QCOMPARE(at(8, 8), palette.window);
        QCOMPARE(at(20, 9), QColor(0x64, 0x64, 0xd7));
        QCOMPARE(at(20, 10), QColor(0xb4, 0xb4, 0xff));
        QCOMPARE(at(42, 42), palette.outline);
        QCOMPARE(at(46, 7), QColor(135, 136, 125));
        QCOMPARE(at(47, 8), QColor(182, 182, 195));
        QCOMPARE(at(60, 9), QColor(172, 172, 185));
        QCOMPARE(at(60, 10), QColor(192, 192, 195));
    }

    void size_data()
    {
        QTest::addColumn<int>("width");
        QTest::addColumn<QSize>("screen");
        QTest::addColumn<int>("label");
        QTest::addColumn<WorldViewSettings>("settings");
        QTest::addColumn<QSize>("size");
        const QSize landscape(1600, 900);
        const QSize portrait(900, 1600);
        const WorldViewSettings both;
        const WorldViewSettings current { .currentDesk = true, .deskHeight = std::nullopt };
        // Measured in fvwm-rig: FvwmPager drew 19-pixel labels over 95-pixel desks.
        QTest::newRow("rig") << 169 << landscape << 19 << both << QSize(169, 228);
        QTest::newRow("rounded page") << 149 << landscape << 19 << both << QSize(149, 206);
        QTest::newRow("portrait") << 90 << portrait << 10 << both << QSize(90, 340);
        QTest::newRow("current desk") << 169 << landscape << 19 << current << QSize(169, 114);
        QTest::newRow("square") << 169 << landscape << 19 << WorldViewSettings { .deskHeight = 100 }
                                << QSize(169, 376);
        QTest::newRow("rounded desk height")
            << 149 << landscape << 19 << WorldViewSettings { .deskHeight = 75 } << QSize(149, 262);
        QTest::newRow("square current desk")
            << 90 << portrait << 10 << WorldViewSettings { .currentDesk = true, .deskHeight = 100 }
            << QSize(90, 100);
    }

    void size()
    {
        QFETCH(int, width);
        QFETCH(QSize, screen);
        QFETCH(int, label);
        QFETCH(WorldViewSettings, settings);
        QFETCH(QSize, size);
        QCOMPARE(pagerSize(width, screen, label, settings), size);
    }

    // The pager of the rig's size fills the well of a widget 20 pixels wider and 8 taller.
    void pagerFillsTheWell() { QCOMPARE(pagerArea(QSize(189, 236)), QRect(10, 4, 169, 228)); }

    void fontName()
    {
        QFont font(u"DejaVu Sans"_s);
        font.setPixelSize(13);
        QCOMPARE(xftName(font), u"xft:DejaVu Sans:pixelsize=13:weight=regular"_s);
        font.setWeight(QFont::Bold);
        font.setItalic(true);
        QCOMPARE(xftName(font), u"xft:DejaVu Sans:pixelsize=13:weight=bold:slant=italic"_s);
    }

    // FvwmPager starts once, from the last line, with its old instance gone and everything it
    // reads already sent.
    void launchOrder()
    {
        const QStringList commands
            = pagerLaunch(Palette(), u"xft:Sans"_s, QSize(149, 206), WorldViewSettings());
        QVERIFY(commands.first().startsWith(u"KillModule FvwmPager "_s));
        QVERIFY(commands.last().startsWith(u"Module FvwmPager "_s));
        QCOMPARE(std::ranges::count_if(commands,
                     [](const QString& c) { return c.startsWith(u"Module FvwmPager "_s); }),
            1);
        QVERIFY(commands.contains(u"*MuonWorldView: Geometry 149x206"_s));
        QVERIFY(commands.contains(u"*MuonWorldView: Font xft:Sans"_s));
    }

    void miniIconsFollowTheSetting()
    {
        const auto count = [](bool icons) {
            WorldViewSettings settings;
            settings.icons = icons;
            return pagerLaunch(Palette(), u"xft:Sans"_s, QSize(149, 206), settings)
                .count(u"*MuonWorldView: MiniIcons"_s);
        };
        QCOMPARE(count(true), 1);
        QCOMPARE(count(false), 0);
    }

    void desksShown_data()
    {
        QTest::addColumn<bool>("currentDesk");
        QTest::addColumn<QString>("rows");
        QTest::addColumn<QString>("module");
        QTest::newRow("both") << false << u"*MuonWorldView: Rows 2"_s
                              << u"Module FvwmPager MuonWorldView 0 1"_s;
        QTest::newRow("current") << true << u"*MuonWorldView: Rows 1"_s
                                 << u"Module FvwmPager MuonWorldView *"_s;
    }

    void desksShown()
    {
        QFETCH(bool, currentDesk);
        QFETCH(QString, rows);
        QFETCH(QString, module);
        WorldViewSettings settings;
        settings.currentDesk = currentDesk;
        const QStringList commands
            = pagerLaunch(Palette(), u"xft:Sans"_s, QSize(149, 206), settings);
        QVERIFY(commands.contains(rows));
        QCOMPARE(commands.last(), module);
    }

    void offeredBeforeFvwmMflSetsItsSocket()
    {
        // Not under /tmp, which may be mounted noexec.
        QTemporaryDir bin(QDir::current().filePath(u"path-XXXXXX"_s));
        QFile command(bin.filePath(u"FvwmCommand"_s));
        QVERIFY(command.open(QIODevice::WriteOnly));
        command.setPermissions(QFile::ExeOwner | QFile::ReadOwner);
        qputenv("PATH", QFile::encodeName(bin.path()));
        qunsetenv("FVWMMFL_SOCKET");
        qputenv("FVWM_IS_FVWM3", "1");
        QVERIFY(fvwmReachable());
        qunsetenv("FVWM_IS_FVWM3");
        QVERIFY(!fvwmReachable());
    }

    void colorsetsNamedAreSent()
    {
        const QStringList colorsets = pagerColorsets(Palette());
        const QRegularExpression named(u"^\\*MuonWorldView: \\w*Colorset (\\d+)$"_s);
        int count = 0;
        for (const QString& command :
            pagerLaunch(Palette(), u"xft:Sans"_s, QSize(149, 206), WorldViewSettings())) {
            const QRegularExpressionMatch match = named.match(command);
            if (!match.hasMatch())
                continue;
            ++count;
            const QString defined = u"Colorset "_s + match.captured(1) + u' ';
            QVERIFY2(std::ranges::any_of(
                         colorsets, [&defined](const QString& c) { return c.startsWith(defined); }),
                qPrintable(command));
        }
        QCOMPARE(count, 4);
    }

    void colorsetsFollowThePalette()
    {
        Palette palette;
        const QStringList before = pagerColorsets(palette);
        palette.desk = QColor(0x30, 0x40, 0x50);
        palette.currentDesk = QColor(0x60, 0x70, 0x80);
        palette.window = QColor(0x90, 0xa0, 0x30);
        const QStringList after = pagerColorsets(palette);
        for (qsizetype i = 0; i < before.size(); ++i)
            QVERIFY(before[i] != after[i]);
    }

    void settingsComeFromTheStore()
    {
        const ItemStore store(u"worldview"_s,
            { { u"pager"_s, u"true"_s }, { u"currentDesk"_s, u"true"_s },
                { u"deskHeight"_s, u"100"_s } });
        QCOMPARE(readWorldViewSettings(store), (WorldViewSettings { true, true, 100 }));
        QCOMPARE(readWorldViewSettings(ItemStore(u"worldview"_s, { })), WorldViewSettings());
    }

    void badSettingsFallBack_data()
    {
        QTest::addColumn<QString>("key");
        QTest::addColumn<QString>("text");
        QTest::newRow("pager") << u"pager"_s << u"sometimes"_s;
        QTest::newRow("current desk") << u"currentDesk"_s << u"yes"_s;
        QTest::newRow("desk height") << u"deskHeight"_s << u"0"_s;
        QTest::newRow("text for a desk height") << u"deskHeight"_s << u"tall"_s;
    }

    void badSettingsFallBack()
    {
        QFETCH(QString, key);
        QFETCH(QString, text);
        const ItemStore store(u"worldview"_s, { { key, text } });
        QTest::ignoreMessage(QtWarningMsg, qPrintable(u"worldview/%1: bad value"_s.arg(key)));
        QCOMPARE(readWorldViewSettings(store), WorldViewSettings());
    }

    void chosenSettingsAreWrittenToTheStore()
    {
        const Palette palette;
        ItemStore store(u"worldview"_s, { });
        WorldView view(palette, &store, nullptr, nullptr);
        const WorldViewSettings asked { true, true, 75 };
        view.setSettings(asked);
        QCOMPARE(readWorldViewSettings(store), asked);
        view.setSettings({ true, false, std::nullopt });
        QCOMPARE(readWorldViewSettings(store), (WorldViewSettings { true, false, std::nullopt }));
        QVERIFY(!store.values().contains(u"deskHeight"_s));
    }
};

QTEST_MAIN(WorldViewTest)
#include "worldview_test.moc"
