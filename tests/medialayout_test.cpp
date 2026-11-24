#include "widgets/medialayout.h"

#include <QTest>

using namespace Qt::StringLiterals;
using namespace std::chrono;

namespace {

constexpr int buttonHeight = 22;
constexpr std::array<int, 2> both { 16, 16 };
// Title and subtitle, the gap under them, and the buttons.
constexpr int bare = 16 + 16 + 6 + buttonHeight;
// The gap over the trackbar, the trackbar, and the times 2 under it.
constexpr int trackbar = 6 + 16 + 2 + 16;

} // namespace

class MediaLayoutTest : public QObject {
    Q_OBJECT

private slots:
    void height_data()
    {
        QTest::addColumn<int>("width");
        QTest::addColumn<QSize>("art");
        QTest::addColumn<bool>("track");
        QTest::addColumn<int>("height");
        QTest::newRow("bare") << 153 << QSize() << false << bare;
        QTest::newRow("trackbar") << 153 << QSize() << true << bare + trackbar;
        // The well is as wide as the lines, with a gap under it.
        QTest::newRow("square art") << 153 << QSize(300, 300) << false << bare + 141 + 6;
        QTest::newRow("wide art") << 150 << QSize(320, 180) << true << bare + 78 + 6 + trackbar;
        QTest::newRow("tall art stays square") << 150 << QSize(100, 400) << false << bare + 138 + 6;
    }

    void height()
    {
        QFETCH(int, width);
        QFETCH(QSize, art);
        QFETCH(bool, track);
        QFETCH(int, height);
        const MediaLayout l = mediaLayout(width, both, art, track, buttonHeight);
        QCOMPARE(l.height, height);
        QCOMPARE(l.art.isNull(), art.isEmpty());
        QCOMPARE(l.track.isNull(), !track);
        QCOMPARE(l.times.isNull(), !track);
    }

    void rows()
    {
        const MediaLayout l = mediaLayout(153, both, QSize(300, 200), true, buttonHeight);
        for (const QRect& r : { l.title, l.subtitle, l.art, l.track, l.times }) {
            QCOMPARE(r.left(), 6);
            QCOMPARE(r.right(), 153 - 1 - 6);
        }
        QCOMPARE(l.title.top(), 0);
        QCOMPARE(l.subtitle.top(), l.title.bottom() + 1);
        QCOMPARE(l.art.top(), l.subtitle.bottom() + 1 + 6);
        QCOMPARE(l.buttons.front().top(), l.art.bottom() + 1 + 6);
        QCOMPARE(l.track.top(), l.buttons.front().bottom() + 1 + 6);
        QCOMPARE(l.times.top(), l.track.bottom() + 1 + 2);
        QCOMPARE(l.height, l.times.bottom() + 1);

        const MediaLayout bare = mediaLayout(153, both, QSize(), false, buttonHeight);
        QCOMPARE(bare.buttons.front().top(), bare.subtitle.bottom() + 1 + 6);
        QCOMPARE(bare.height, bare.buttons.front().bottom() + 1);
    }

    void lineHeight_data()
    {
        QTest::addColumn<int>("points");
        QTest::addColumn<int>("height");
        QTest::newRow("panel's size") << 10 << 16;
        QTest::newRow("smallest") << 6 << 10;
        QTest::newRow("rounded up") << 8 << 13;
        QTest::newRow("rounded down") << 12 << 19;
        QTest::newRow("largest") << 48 << 77;
    }

    void lineHeight()
    {
        QFETCH(int, points);
        QFETCH(int, height);
        QCOMPARE(lineHeightAt(points), height);
    }

    void lines_data()
    {
        QTest::addColumn<int>("title");
        QTest::addColumn<int>("subtitle");
        QTest::addColumn<int>("buttonsTop");
        QTest::newRow("both") << 16 << 16 << 16 + 16 + 6;
        QTest::newRow("sized") << 19 << 13 << 19 + 13 + 6;
        QTest::newRow("title only") << 16 << 0 << 16 + 6;
        QTest::newRow("subtitle only") << 0 << 16 << 16 + 6;
        QTest::newRow("neither, nor the gap") << 0 << 0 << 0;
    }

    void lines()
    {
        QFETCH(int, title);
        QFETCH(int, subtitle);
        QFETCH(int, buttonsTop);
        const MediaLayout l = mediaLayout(153, { title, subtitle }, QSize(), false, buttonHeight);
        QCOMPARE(l.title.isNull(), title == 0);
        QCOMPARE(l.subtitle.isNull(), subtitle == 0);
        QCOMPARE(l.title.height(), title);
        QCOMPARE(l.subtitle.height(), subtitle);
        if (title > 0)
            QCOMPARE(l.title.top(), 0);
        if (subtitle > 0)
            QCOMPARE(l.subtitle.top(), title);
        QCOMPARE(l.buttons.front().top(), buttonsTop);
        QCOMPARE(l.height, buttonsTop + buttonHeight);
    }

    void buttonsSpanTheLines()
    {
        const MediaLayout l = mediaLayout(153, both, QSize(), false, buttonHeight);
        QCOMPARE(l.buttons.front().left(), l.title.left());
        QCOMPARE(l.buttons.back().right(), l.title.right());
        for (const QRect& button : l.buttons)
            QVERIFY(std::abs(button.width() - l.buttons.front().width()) <= 1);
    }

    void buttonsTakeTheirHeight()
    {
        const MediaLayout l = mediaLayout(153, both, QSize(), true, 30);
        for (const QRect& button : l.buttons)
            QCOMPARE(button.height(), 30);
        QCOMPARE(l.height,
            mediaLayout(153, both, QSize(), true, buttonHeight).height - buttonHeight + 30);
    }

    void track()
    {
        const QRect contents(9, 40, 135, 4);
        QCOMPARE(trackFill(60s, 120s), trackRange / 2);
        QCOMPARE(trackFill(200s, 120s), trackRange);
        QCOMPARE(trackPosition(contents, contents.left(), 120s), 0s);
        QCOMPARE(trackPosition(contents, contents.left() + contents.width(), 120s), 120s);
        QCOMPARE(trackPosition(contents, contents.left() + contents.width() / 3, 135s), 45s);
        QCOMPARE(trackPosition(contents, -50, 120s), 0s);
    }

    void time_data()
    {
        QTest::addColumn<qint64>("ms");
        QTest::addColumn<QString>("text");
        QTest::newRow("start") << qint64(0) << u"0:00"_s;
        QTest::newRow("part of a second") << qint64(59'999) << u"0:59"_s;
        QTest::newRow("minutes") << qint64(151'000) << u"2:31"_s;
        QTest::newRow("just under an hour") << qint64(3'599'000) << u"59:59"_s;
        QTest::newRow("an hour") << qint64(3'600'000) << u"1:00:00"_s;
        QTest::newRow("hours") << qint64(37'805'000) << u"10:30:05"_s;
    }

    void time()
    {
        QFETCH(qint64, ms);
        QFETCH(QString, text);
        QCOMPARE(trackTime(milliseconds(ms)), text);
    }

    void nextSecond()
    {
        QCOMPARE(untilNextSecond(0s, 1), 1000ms);
        QCOMPARE(untilNextSecond(2'250ms, 1), 750ms);
        QCOMPARE(untilNextSecond(2'250ms, 2), 375ms);
        QCOMPARE(untilNextSecond(2'250ms, 0.5), 1500ms);
        QCOMPARE(untilNextSecond(microseconds(999'999), 1), 1ms);
    }

    void marquee()
    {
        QCOMPARE(marqueeStep(0, 0), 0);
        QCOMPARE(marqueeStep(5, 10), 6);
        QCOMPARE(marqueeStep(9, 10), 0);
    }
};

QTEST_GUILESS_MAIN(MediaLayoutTest)
#include "medialayout_test.moc"
