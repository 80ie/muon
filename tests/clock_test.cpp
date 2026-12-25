#include "paint/font.h"
#include "palette/palette.h"
#include "sdk/fontgroup.h"
#include "widgets/clock.h"
#include "widgets/clockformat.h"
#include "widgets/clocklayout.h"
#include "widgets/itemstore.h"

#include <QFontMetrics>
#include <QSignalSpy>
#include <QTest>

using namespace Qt::StringLiterals;
using Parts = std::vector<FormatPart>;
using Lines = std::vector<ClockLine>;

namespace {

const QDateTime friday(QDate(2026, 11, 13), QTime(9, 41, 5));
const QString photons = u"%a-%d %I:%M%p"_s;
const paint::FontParts bold { u"PrimaSans BT"_s, u"Bold"_s, paint::FontQuality::Plain, 16 };

QFont sized(int points)
{
    paint::FontChoice choice = paint::textChoice();
    choice.points = points;
    return paint::font(choice);
}

} // namespace

class ClockTest : public QObject {
    Q_OBJECT

private slots:
    void initTestCase() { paint::addFonts(); }

    void msecsToNextTick_data()
    {
        QTest::addColumn<QTime>("now");
        QTest::addColumn<bool>("seconds");
        QTest::addColumn<int>("msecs");
        QTest::newRow("before a minute") << QTime(11, 59, 59, 500) << false << 500;
        QTest::newRow("on a minute") << QTime(12, 0) << false << 60'000;
        QTest::newRow("within a second") << QTime(12, 0, 0, 250) << true << 750;
        QTest::newRow("before midnight") << QTime(23, 59, 30) << false << 30'000;
    }

    void msecsToNextTick()
    {
        QFETCH(QTime, now);
        QFETCH(bool, seconds);
        QFETCH(int, msecs);
        QCOMPARE(::msecsToNextTick(now, seconds), msecs);
    }

    void formatsAreCodesAndText()
    {
        QCOMPARE(formatParts(u"at %H:%-M"),
            (Parts { { u"at "_s }, { u"%H"_s, true }, { u":"_s }, { u"%-M"_s, true } }));
        QCOMPARE(formatParts(u"%_d%0e%^a%#b"),
            (Parts {
                { u"%_d"_s, true }, { u"%0e"_s, true }, { u"%^a"_s, true }, { u"%#b"_s, true } }));
        QCOMPARE(formatParts(u"100%%d"), (Parts { { u"100%d"_s } }));
        QCOMPARE(formatParts(u"%"), (Parts { { u"%"_s } }));
        QCOMPARE(formatParts(u"%M %"), (Parts { { u"%M"_s, true }, { u" %"_s } }));
        QCOMPARE(formatParts(u"%n%t%Ex%5d%-"), (Parts { { u"%n%t%Ex%5d%-"_s } }));
        QCOMPARE(formatParts(u""), Parts());
    }

    void timesAreFormattedInEnglish()
    {
        const QDateTime evening(QDate(2026, 11, 24), QTime(21, 17));
        QCOMPARE(formatted(photons, friday), u"Fri-13 09:41AM"_s);
        QCOMPARE(formatted(photons, evening), u"Tue-24 09:17PM"_s);
        QCOMPARE(formatted(u"%A %-d %B, 5%%", evening), u"Tuesday 24 November, 5%"_s);
        QVERIFY(!formatted(u"%Z", evening).isEmpty());
    }

    void secondsAreSeen_data()
    {
        QTest::addColumn<QString>("format");
        QTest::addColumn<bool>("seconds");
        for (const QString& code : { u"%S"_s, u"%T"_s, u"%s"_s, u"%c"_s })
            QTest::newRow(qPrintable(code)) << code << true;
        QTest::newRow("minutes") << u"%M"_s << false;
        QTest::newRow("literal") << u"%%S"_s << false;
    }

    void secondsAreSeen()
    {
        QFETCH(QString, format);
        QFETCH(bool, seconds);
        QCOMPARE(showsSeconds(format), seconds);
    }

    void oneLineSitsAsPhotons()
    {
        const QFontMetrics metrics(paint::textFont());
        const QString text = formatted(photons, friday);
        const ClockLayout l = clockLayout(127, { { text, paint::textFont() } });
        QCOMPARE(l.height, 21);
        QCOMPARE(metrics.capHeight(), 8);
        // Capitals on rows 6 to 13.
        QCOMPARE(l.rows.front().origin, QPoint((127 - metrics.horizontalAdvance(text)) / 2, 14));
    }

    void aWideLineWrapsAtItsSpaces()
    {
        const QFontMetrics metrics(paint::textFont());
        const int width = metrics.horizontalAdvance(u"Friday 13"_s);
        const ClockLayout l = clockLayout(width, { { u"Friday 13 Nov"_s, paint::textFont() } });
        QCOMPARE(l.rows.size(), 2u);
        QCOMPARE(l.rows[0].text, u"Friday 13"_s);
        QCOMPARE(l.rows[1].text, u"Nov"_s);
        QCOMPARE(l.rows[1].origin.y() - l.rows[0].origin.y(), metrics.height());
    }

    void aLongWordIsCut()
    {
        const QFontMetrics metrics(paint::textFont());
        const ClockLayout l = clockLayout(30, { { u"Wednesday"_s, paint::textFont() } });
        QCOMPARE(l.rows.size(), 1u);
        QCOMPARE(l.rows.front().text, paint::elided(u"Wednesday"_s, metrics, 30));
        QVERIFY(l.rows.front().text.endsWith(u"..."_s));
    }

    void aLineThatFitsIsUntouched()
    {
        const ClockLayout l = clockLayout(500, { { u"  a   b "_s, paint::textFont() } });
        QCOMPARE(l.rows.front().text, u"  a   b "_s);
    }

    void linesStackInTheirFonts()
    {
        const QFontMetrics small(paint::textFont());
        const QFontMetrics big(sized(16));
        const ClockLayout l = clockLayout(500,
            { { u"09:41"_s, sized(16) }, { QString(), paint::textFont() },
                { u"Friday"_s, paint::textFont() } });
        QCOMPARE(l.rows.size(), 3u);
        QCOMPARE(l.height, big.height() + 2 * small.height() + 21 - small.height());
        const int top = l.rows[2].origin.y() - small.capHeight();
        QVERIFY(top > l.rows[0].origin.y());
        QVERIFY(l.rows[2].origin.y() < l.height);
    }

    void linesLieSideBySide()
    {
        const QFontMetrics small(paint::textFont());
        const QFontMetrics big(sized(16));
        const ClockLayout l
            = clockRow(50, { { u"09:41"_s, sized(16) }, { u"Friday 13"_s, paint::textFont() } });
        QCOMPARE(l.rows.size(), 2u);
        QCOMPARE(l.rows[0].origin.x(), 5);
        const int second = 5 + big.horizontalAdvance(u"09:41"_s) + 8;
        QCOMPARE(l.rows[1].origin.x(), second);
        QCOMPARE(l.width, second + small.horizontalAdvance(u"Friday 13"_s) + 5);
        QCOMPARE(l.height, 50);
        // Each font's capitals are centred by themselves.
        QCOMPARE(l.rows[0].origin.y(), (50 + big.capHeight()) / 2);
        QCOMPARE(l.rows[1].origin.y(), (50 + small.capHeight()) / 2);
    }

    void anEmptyLineTakesNoRoomInARow()
    {
        const ClockText text { u"09:41"_s, paint::textFont() };
        const ClockText empty { QString(), sized(16) };
        const ClockLayout l = clockRow(24, { empty, text, empty });
        QCOMPARE(l.rows.size(), 1u);
        QCOMPARE(l.rows[0].origin.x(), 5);
        QCOMPARE(l.width, clockRow(24, { text }).width);
    }

    // Photon's clock at 57 px of shelf has its capitals on rows 21 to 28 of the 50 in its box.
    void oneLineInARowSitsAsPhotons()
    {
        QCOMPARE(clockRow(50, { { u"Wed-25"_s, paint::textFont() } }).rows[0].origin.y(), 29);
    }

    void aRowsWidthIsToldWhenItChanges()
    {
        const Palette palette;
        ItemStore store(u"clock"_s, { { u"lines"_s, QStringList { u"%A"_s } } });
        Clock clock(palette, &store, nullptr);
        clock.setSide(Qt::BottomEdge);
        clock.resize(100, 24);
        clock.setTime(friday);
        QSignalSpy changed(&clock, &ShelfWidget::lengthChanged);
        clock.setTime(friday.addSecs(60));
        QCOMPARE(changed.count(), 0);
        clock.setTime(friday.addDays(1));
        QCOMPARE(changed.count(), 1);
        const QFontMetrics metrics(paint::textFont());
        QCOMPARE(clock.widthForHeight(24), metrics.horizontalAdvance(u"Saturday"_s) + 10);
    }

    void aClockGoesToARowAndBack()
    {
        const Palette palette;
        ItemStore store(u"clock"_s, { });
        Clock clock(palette, &store, nullptr);
        clock.setTime(friday);
        clock.resize(127, 24);
        const QImage column = clock.grab().toImage();
        clock.setSide(Qt::TopEdge);
        QVERIFY(clock.grab().toImage() != column);
        clock.setSide(Qt::LeftEdge);
        QCOMPARE(clock.grab().toImage(), column);
    }

    void aNewClockHasPhotonsLine()
    {
        const ItemStore store(u"clock"_s, { });
        QCOMPARE(readLines(store), (Lines { { photons, { } } }));
        const ItemStore empty(u"clock"_s, { { u"lines"_s, QStringList() } });
        QCOMPARE(readLines(empty), (Lines { { photons, { } } }));
    }

    void linesComeFromTheStore()
    {
        const ItemStore store(u"clock"_s,
            { { u"lines"_s, QStringList { u"%H"_s, u"%M"_s } }, { u"line2Points"_s, 12 },
                { u"showDate"_s, false } });
        QCOMPARE(readLines(store), (Lines { { u"%H"_s, { } }, { u"%M"_s, { .points = 12 } } }));
    }

    void anOlderClockIsRead_data()
    {
        QTest::addColumn<QVariantMap>("values");
        QTest::addColumn<QString>("format");
        const auto row
            = [](const char* name, bool date, bool seconds, bool ampm, const QString& format) {
                  QTest::newRow(name) << QVariantMap { { u"showDate"_s, date },
                      { u"showSeconds"_s, seconds }, { u"ampm"_s, ampm } }
                                      << format;
              };
        row("all on", true, true, true, u"%a-%d %I:%M:%S%p"_s);
        row("no date", false, false, true, u"%I:%M %p"_s);
        row("24 hours", true, false, false, u"%a-%d %H:%M"_s);
        row("time", false, false, false, u"%H:%M"_s);
        QTest::newRow("seconds alone")
            << QVariantMap { { u"showSeconds"_s, true } } << u"%a-%d %I:%M:%S%p"_s;
        QTest::newRow("a font alone") << QVariantMap { { u"points"_s, 12 } } << photons;
    }

    void anOlderClockIsRead()
    {
        QFETCH(QVariantMap, values);
        QFETCH(QString, format);
        const ItemStore store(u"clock"_s, values);
        const Lines lines = readLines(store);
        QCOMPARE(lines.size(), 1u);
        QCOMPARE(lines.front().format, format);
        QCOMPARE(store.values(), values);
    }

    void theOldFontIsTheLines()
    {
        const ItemStore store(u"clock"_s,
            { { u"font"_s, u"PrimaSans BT"_s }, { u"style"_s, u"Bold"_s },
                { u"quality"_s, u"plain"_s }, { u"points"_s, 16 } });
        QCOMPARE(readLines(store), (Lines { { photons, bold } }));
    }

    void theFirstChangeDropsTheOldKeys()
    {
        const Palette palette;
        ItemStore store(u"clock"_s,
            { { u"showDate"_s, false }, { u"showSeconds"_s, true }, { u"ampm"_s, false },
                { u"font"_s, u"Fixed"_s }, { u"style"_s, u"Bold"_s }, { u"quality"_s, u"plain"_s },
                { u"points"_s, 16 }, { u"time"_s, u"HH:mm"_s }, { u"date"_s, u"dddd"_s },
                { u"timeSize"_s, u"big"_s }, { u"dateSize"_s, u"0"_s },
                { u"formats"_s, QStringList { u"HH:mm"_s } } });
        const QVariantMap older = store.values();
        Clock clock(palette, &store, nullptr);
        QCOMPARE(store.values(), older);
        clock.setLines({ { u"%H"_s, { } } });
        QCOMPARE(store.values(), (QVariantMap { { u"lines"_s, QStringList { u"%H"_s } } }));
    }

    void chosenLinesAreWrittenToTheStore()
    {
        const Palette palette;
        ItemStore store(u"clock"_s, { });
        Clock clock(palette, &store, nullptr);
        const Lines two { { u"%H:%M"_s, bold }, { u"%A"_s, { .points = 10 } } };
        clock.setLines(two);
        QCOMPARE(readLines(store), two);
        clock.setLines({ { u"%S"_s, { } } });
        QCOMPARE(store.values(), (QVariantMap { { u"lines"_s, QStringList { u"%S"_s } } }));
    }

    void aBiggerFontMakesATallerClock()
    {
        const Palette palette;
        ItemStore store(u"clock"_s, { });
        Clock clock(palette, &store, nullptr);
        clock.setTime(friday);
        QCOMPARE(clock.heightForWidth(500), 21);
        QSignalSpy changed(&clock, &ShelfWidget::lengthChanged);
        clock.setLines({ { photons, bold } });
        QVERIFY(clock.heightForWidth(500) > 21);
        QVERIFY(changed.count() > 0);
    }

    void theWorkspacesFontFillsTheClocksUnsetParts()
    {
        const Palette palette;
        ItemStore store(u"clock"_s, { });
        Clock clock(palette, &store, nullptr);
        clock.setTime(friday);
        QSignalSpy changed(&clock, &ShelfWidget::lengthChanged);
        paint::FontChoice big = paint::textChoice();
        big.points = 16;
        clock.setWorkspaceFont(big);
        QCOMPARE(changed.count(), 1);
        QVERIFY(clock.heightForWidth(500) > 21);
        clock.setLines({ { photons, { .points = 8 } } });
        QCOMPARE(clock.heightForWidth(500), 21);
    }
};

QTEST_MAIN(ClockTest)
#include "clock_test.moc"
