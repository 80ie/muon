#include "paint/font.h"
#include "palette/palette.h"
#include "sdk/fontgroup.h"
#include "widgets/clock.h"
#include "widgets/clocklayout.h"
#include "widgets/itemstore.h"

#include <QFontMetrics>
#include <QTest>

using namespace Qt::StringLiterals;

namespace {

// Where each column starts in `line`: at its start and after each run of two spaces or more.
QList<qsizetype> columnStarts(const QString& line)
{
    QList<qsizetype> starts { 0 };
    for (qsizetype i = 2; i < line.size(); ++i)
        if (line[i] != u' ' && line[i - 1] == u' ' && line[i - 2] == u' ')
            starts.append(i);
    return starts;
}

constexpr int line = 21;

// Photon's chain, longest first.
const QStringList chain { u"Fri-13 09:41AM"_s, u"09:41 AM"_s, u"09:41"_s };

} // namespace

class ClockTest : public QObject {
    Q_OBJECT

private slots:
    void initTestCase() { paint::addFonts(); }

    void showsSeconds_data()
    {
        QTest::addColumn<QString>("format");
        QTest::addColumn<bool>("seconds");
        QTest::newRow("minutes") << "hh:mmAP" << false;
        QTest::newRow("seconds") << "HH:mm:ss" << true;
        QTest::newRow("quoted") << "h 'seconds'" << false;
        QTest::newRow("after an escaped quote") << "h 'o''clock' ss" << true;
        QTest::newRow("date") << "ddd MM.dd" << false;
    }

    void showsSeconds()
    {
        QFETCH(QString, format);
        QFETCH(bool, seconds);
        QCOMPARE(::showsSeconds(format), seconds);
    }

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

    void syntaxColumnsLineUp_data()
    {
        QTest::addColumn<QDate>("day");
        QTest::newRow("May") << QDate(2026, 5, 6);
        QTest::newRow("November") << QDate(2026, 11, 18);
    }

    void syntaxColumnsLineUp()
    {
        QFETCH(QDate, day);
        const QStringList lines = syntaxSheet(QDateTime(day, QTime(9, 5))).split(u'\n');
        QCOMPARE(lines.size(), 8);
        const QList<qsizetype> starts = columnStarts(lines.front());
        QCOMPARE(starts.size(), 6);
        for (const QString& line : lines)
            QCOMPARE(starts.first(columnStarts(line).size()), columnStarts(line));
    }

    void sheetListsTheTokens()
    {
        const QDateTime now(QDate(2026, 11, 18), QTime(9, 5));
        const QList<std::pair<QString, QString>> tokens = syntaxTokens(now);
        QVERIFY(tokens.contains({ u"mm"_s, u"05"_s }));
        QVERIFY(tokens.contains({ u"\\n"_s, u"new line"_s }));
        const QString sheet = syntaxSheet(now);
        for (const auto& [token, gives] : tokens)
            QVERIFY2(sheet.contains(token + u"  "_s), qPrintable(token));
    }

    void formatLinesRoundTrip()
    {
        const QStringList formats { u"ddd-dd hh:mmAP"_s, u"hh:mm\nAP"_s, u"HH:mm"_s };
        QCOMPARE(formatLines(formats), u"ddd-dd hh:mmAP\nhh:mm\\nAP\nHH:mm"_s);
        QCOMPARE(formatsFromLines(formatLines(formats)), formats);
    }

    void emptyLinesAreNoFormat()
    {
        QCOMPARE(formatsFromLines(u"\nHH:mm\n\n"_s), QStringList { u"HH:mm"_s });
        QVERIFY(formatsFromLines(QString()).isEmpty());
    }

    void firstThatFitsWins()
    {
        const QFontMetrics metrics(paint::textFont());
        for (const QString& text : chain) {
            const ClockLayout l
                = clockLayout(metrics.horizontalAdvance(text), metrics, chain, line);
            QCOMPARE(l.lines.size(), 1u);
            QCOMPARE(l.lines.front().text, text);
        }
        QCOMPARE(clockLayout(500, metrics, chain, line).lines.front().text, chain.front());
    }

    void noneFittingShowsNothing()
    {
        const QFontMetrics metrics(paint::textFont());
        const ClockLayout l
            = clockLayout(metrics.horizontalAdvance(chain.back()) - 1, metrics, chain, line);
        QVERIFY(l.lines.empty());
        QCOMPARE(l.height, 21);
        QVERIFY(clockLayout(500, metrics, { }, line).lines.empty());
    }

    void everyLineMustFit()
    {
        const QFontMetrics metrics(paint::textFont());
        const QStringList texts { u"09:41AM\nFriday-13 November"_s, u"09:41 AM\nFri-13"_s };
        const int width = metrics.horizontalAdvance(u"09:41 AM"_s);
        const ClockLayout l = clockLayout(width, metrics, texts, line);
        QCOMPARE(l.lines.size(), 2u);
        QCOMPARE(l.lines.back().text, u"Fri-13"_s);
    }

    void oneLineSitsAsPhotons()
    {
        const QFontMetrics metrics(paint::textFont());
        const int width = 127;
        const ClockLayout l = clockLayout(width, metrics, chain, line);
        QCOMPARE(l.height, 21);
        QCOMPARE(metrics.capHeight(), 8);
        // Capitals on rows 6 to 13.
        QCOMPARE(l.lines.front().origin.y(), 14);
        QCOMPARE(
            l.lines.front().origin.x(), (width - metrics.horizontalAdvance(chain.front())) / 2);
    }

    void moreLinesAddTheLineSpacing()
    {
        const QFontMetrics metrics(paint::textFont());
        const int step = metrics.lineSpacing();
        const ClockLayout one = clockLayout(127, metrics, { u"Fri-13"_s }, line);
        const ClockLayout three = clockLayout(127, metrics, { u"Fri\n13\n09:41"_s }, line);
        QCOMPARE(three.height, one.height + 2 * step);
        QCOMPARE(three.lines.size(), 3u);
        QCOMPARE(three.lines[0].origin.y(), one.lines[0].origin.y());
        QCOMPARE(three.lines[1].origin.y() - three.lines[0].origin.y(), step);
        QCOMPARE(three.lines[2].origin.y() - three.lines[1].origin.y(), step);
        const int centred = (127 - metrics.horizontalAdvance(u"09:41"_s)) / 2;
        QCOMPARE(three.lines[2].origin.x(), centred);
    }

    void formatsComeFromTheStore_data()
    {
        QTest::addColumn<QVariantMap>("values");
        QTest::addColumn<QStringList>("formats");
        const QStringList standard { u"ddd-dd hh:mmAP"_s, u"hh:mm AP"_s, u"HH:mm"_s };
        QTest::newRow("absent") << QVariantMap() << standard;
        QTest::newRow("none") << QVariantMap { { u"formats"_s, QString() } } << standard;
        QTest::newRow("empty strings")
            << QVariantMap { { u"formats"_s, QStringList { QString(), QString() } } } << standard;
        QTest::newRow("one") << QVariantMap { { u"formats"_s, u"HH:mm"_s } }
                             << QStringList { u"HH:mm"_s };
        QTest::newRow("empty ones are dropped") << QVariantMap {
            { u"formats"_s, QStringList { u"HH:mm"_s, QString(), u"hh:mm AP"_s } }
        } << QStringList { u"HH:mm"_s, u"hh:mm AP"_s };
    }

    void formatsComeFromTheStore()
    {
        QFETCH(QVariantMap, values);
        QFETCH(QStringList, formats);
        ItemStore store(u"clock"_s, values);
        QCOMPARE(readFormats(store), formats);
    }

    void chosenFormatsAreWrittenToTheStore()
    {
        const Palette palette;
        ItemStore store(u"clock"_s, { });
        Clock clock(palette, &store, nullptr);
        const QStringList formats { u"HH:mm:ss"_s, u"MM.dd.yyyy\ndddd"_s, u"dddd, MMM d"_s };
        clock.setFormats(formats);
        QCOMPARE(readFormats(store), formats);
        clock.setFormats({ u"HH:mm"_s });
        QCOMPARE(readFormats(store), QStringList { u"HH:mm"_s });
    }

    void aBiggerFontMakesATallerClock()
    {
        paint::addFonts();
        const Palette palette;
        ItemStore store(u"clock"_s, { });
        Clock clock(palette, &store, nullptr);
        clock.setTime(QDateTime(QDate(2026, 11, 13), QTime(9, 41)));
        QCOMPARE(clock.heightForWidth(500), 21);
        clock.setTextFont({ u"PrimaSans BT"_s, u"Bold"_s, paint::FontQuality::Plain, 16 });
        QVERIFY(clock.heightForWidth(500) > 21);
        QCOMPARE(readFont(store, QString(), paint::textChoice()),
            (paint::FontChoice { u"PrimaSans BT"_s, u"Bold"_s, paint::FontQuality::Plain, 16 }));
    }

    void theOldKeysAreDropped()
    {
        ItemStore store(u"clock"_s,
            { { u"time"_s, u"HH:mm"_s }, { u"date"_s, u"dddd"_s }, { u"timeSize"_s, u"big"_s },
                { u"dateSize"_s, u"0"_s }, { u"formats"_s, u"HH:mm"_s } });
        readFormats(store);
        QCOMPARE(store.values(), (QVariantMap { { u"formats"_s, u"HH:mm"_s } }));
    }
};

QTEST_MAIN(ClockTest)
#include "clock_test.moc"
