#include "paint/font.h"
#include "palette/palette.h"
#include "sdk/fontgroup.h"
#include "widgets/clock.h"
#include "widgets/clocklayout.h"
#include "widgets/itemstore.h"

#include <QFontMetrics>
#include <QSignalSpy>
#include <QTest>

using namespace Qt::StringLiterals;

namespace {

constexpr int line = 21;

const QDateTime friday(QDate(2026, 11, 13), QTime(9, 41, 5));

// Photon's chain with the default parts, longest first.
const QStringList chain = clockTexts(friday, ClockParts());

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

    void textsDropWhatIsOn_data()
    {
        QTest::addColumn<ClockParts>("parts");
        QTest::addColumn<QStringList>("texts");
        QTest::newRow("Photon's default")
            << ClockParts() << QStringList { u"Fri-13 09:41AM"_s, u"09:41 AM"_s, u"09:41"_s };
        QTest::newRow("all on") << ClockParts { true, true, true }
                                << QStringList { u"Fri-13 09:41:05AM"_s, u"09:41:05 AM"_s,
                                       u"09:41 AM"_s, u"09:41"_s };
        QTest::newRow("no date") << ClockParts { false, true, true }
                                 << QStringList { u"09:41:05 AM"_s, u"09:41 AM"_s, u"09:41"_s };
        QTest::newRow("24 hours") << ClockParts { true, true,
            false } << QStringList { u"Fri-13 09:41:05"_s, u"09:41:05"_s, u"09:41"_s };
        QTest::newRow("date and time")
            << ClockParts { true, false, false } << QStringList { u"Fri-13 09:41"_s, u"09:41"_s };
        QTest::newRow("time and AM/PM")
            << ClockParts { false, false, true } << QStringList { u"09:41 AM"_s, u"09:41"_s };
        QTest::newRow("time") << ClockParts { false, false, false } << QStringList { u"09:41"_s };
    }

    void textsDropWhatIsOn()
    {
        QFETCH(ClockParts, parts);
        QFETCH(QStringList, texts);
        QCOMPARE(clockTexts(friday, parts), texts);
    }

    void afternoonsAreTwelveHoursOnlyWithAmPm()
    {
        const QDateTime evening(QDate(2026, 11, 24), QTime(21, 17));
        QCOMPARE(clockTexts(evening, ClockParts()).front(), u"Tue-24 09:17PM"_s);
        QCOMPARE(clockTexts(evening, { true, false, false }).front(), u"Tue-24 21:17"_s);
    }

    void firstThatFitsWins_data()
    {
        QTest::addColumn<ClockParts>("parts");
        QTest::newRow("default") << ClockParts();
        QTest::newRow("all on") << ClockParts { true, true, true };
        QTest::newRow("24 hours") << ClockParts { true, true, false };
    }

    void firstThatFitsWins()
    {
        QFETCH(ClockParts, parts);
        const QStringList texts = clockTexts(friday, parts);
        const QFontMetrics metrics(paint::textFont());
        for (const QString& text : texts) {
            const ClockLayout l
                = clockLayout(metrics.horizontalAdvance(text), metrics, texts, line);
            QCOMPARE(l.lines.size(), 1u);
            QCOMPARE(l.lines.front().text, text);
        }
        QCOMPARE(clockLayout(500, metrics, texts, line).lines.front().text, texts.front());
    }

    void noneFittingShowsNothing_data() { firstThatFitsWins_data(); }

    void noneFittingShowsNothing()
    {
        QFETCH(ClockParts, parts);
        const QStringList texts = clockTexts(friday, parts);
        const QFontMetrics metrics(paint::textFont());
        const ClockLayout l
            = clockLayout(metrics.horizontalAdvance(texts.back()) - 1, metrics, texts, line);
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

    void partsComeFromTheStore_data()
    {
        QTest::addColumn<QVariantMap>("values");
        QTest::addColumn<ClockParts>("parts");
        QTest::newRow("absent") << QVariantMap() << ClockParts();
        QTest::newRow("all off") << QVariantMap { { u"showDate"_s, false },
            { u"showSeconds"_s, false }, { u"ampm"_s, false } }
                                 << ClockParts { false, false, false };
        QTest::newRow("seconds") << QVariantMap { { u"showSeconds"_s, true } }
                                 << ClockParts { true, true, true };
    }

    void partsComeFromTheStore()
    {
        QFETCH(QVariantMap, values);
        QFETCH(ClockParts, parts);
        ItemStore store(u"clock"_s, values);
        QCOMPARE(readParts(store), parts);
    }

    void chosenPartsAreWrittenToTheStore()
    {
        const Palette palette;
        ItemStore store(u"clock"_s, { });
        Clock clock(palette, &store, nullptr);
        clock.setParts({ false, true, false });
        QCOMPARE(readParts(store), (ClockParts { false, true, false }));
        clock.setParts(ClockParts());
        QCOMPARE(readParts(store), ClockParts());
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
        QCOMPARE(readFont(store, QString()),
            (paint::FontParts { u"PrimaSans BT"_s, u"Bold"_s, paint::FontQuality::Plain, 16 }));
    }

    void theWorkspacesFontFillsTheClocksUnsetParts()
    {
        paint::addFonts();
        const Palette palette;
        ItemStore store(u"clock"_s, { });
        Clock clock(palette, &store, nullptr);
        clock.setTime(QDateTime(QDate(2026, 11, 13), QTime(9, 41)));
        QSignalSpy changed(&clock, &ShelfWidget::heightChanged);
        paint::FontChoice big = paint::textChoice();
        big.points = 16;
        clock.setWorkspaceFont(big);
        QCOMPARE(changed.count(), 1);
        QVERIFY(clock.heightForWidth(500) > 21);
        clock.setTextFont({ .points = 8 });
        QCOMPARE(clock.heightForWidth(500), 21);
    }

    void theOldKeysAreDropped()
    {
        ItemStore store(u"clock"_s,
            { { u"time"_s, u"HH:mm"_s }, { u"date"_s, u"dddd"_s }, { u"timeSize"_s, u"big"_s },
                { u"dateSize"_s, u"0"_s }, { u"formats"_s, QStringList { u"HH:mm"_s } },
                { u"showSeconds"_s, true } });
        QCOMPARE(readParts(store), (ClockParts { true, true, true }));
        QCOMPARE(store.values(), (QVariantMap { { u"showSeconds"_s, true } }));
    }
};

QTEST_MAIN(ClockTest)
#include "clock_test.moc"
