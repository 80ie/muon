#include "palette/palette.h"
#include "widgets/worldview.h"

#include <QDir>
#include <QFile>
#include <QRegularExpression>
#include <QTemporaryDir>
#include <QTest>

#include <algorithm>

using namespace Qt::StringLiterals;

class WorldViewTest : public QObject {
    Q_OBJECT

private slots:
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
        QVERIFY(commands.contains(u"*JianWorldView: Geometry 149x206"_s));
        QVERIFY(commands.contains(u"*JianWorldView: Font xft:Sans"_s));
    }

    void desksShown_data()
    {
        QTest::addColumn<bool>("currentDesk");
        QTest::addColumn<QString>("rows");
        QTest::addColumn<QString>("module");
        QTest::newRow("both") << false << u"*JianWorldView: Rows 2"_s
                              << u"Module FvwmPager JianWorldView 0 1"_s;
        QTest::newRow("current") << true << u"*JianWorldView: Rows 1"_s
                                 << u"Module FvwmPager JianWorldView *"_s;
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
        const QRegularExpression named(u"^\\*JianWorldView: \\w*Colorset (\\d+)$"_s);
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
        palette.face = QColor(0x8a, 0x9a, 0xa2);
        const QStringList after = pagerColorsets(palette);
        for (qsizetype i = 0; i < before.size(); ++i)
            QVERIFY(before[i] != after[i]);
    }
};

QTEST_MAIN(WorldViewTest)
#include "worldview_test.moc"
