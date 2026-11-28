#include "widgets/medialayout.h"

#include <QTest>

using namespace Qt::StringLiterals;
using namespace std::chrono;

namespace {

// The default shares, and the buttons they make at 153 px: 28 wide, 21 tall.
constexpr int share = 75;
constexpr int buttonHeight = 21;
constexpr int fieldHeight = 21;
// The title's field, and both.
using Fields = std::array<bool, 2>;
constexpr Fields title { true, false };
constexpr Fields both { true, true };
// The CD Player's own: a row above, the field and a row under it, the buttons, 2 rows below.
constexpr int bare = 1 + 21 + 1 + buttonHeight + 2;
// The gap over the trackbar in place of the 2 rows below, the trackbar, 2 rows and the times.
constexpr int trackbar = 6 - 2 + 16 + 2 + 16 + 2;
// The well and the row under it.
constexpr int well(int height) { return height + 1; }

} // namespace

class MediaLayoutTest : public QObject {
    Q_OBJECT

private slots:
    void photonsItem()
    {
        // 129 pixels less the box: the field 123 wide, the buttons at 18 and 109 in.
        const MediaLayout l = mediaLayout(127, title, QSize(), false, share, share, fieldHeight);
        QCOMPARE(l.height, 42);
        QCOMPARE(l.title, QRect(2, 1, 123, 21));
        QCOMPARE(l.buttons.front(), QRect(18, 23, 23, 17));
        QCOMPARE(l.buttons.back().right(), 109);
    }

    void height_data()
    {
        QTest::addColumn<int>("width");
        QTest::addColumn<Fields>("fields");
        QTest::addColumn<QSize>("art");
        QTest::addColumn<bool>("track");
        QTest::addColumn<int>("height");
        QTest::newRow("bare") << 153 << title << QSize() << false << bare;
        QTest::newRow("subtitle") << 153 << both << QSize() << false << bare + 22;
        QTest::newRow("trackbar") << 153 << title << QSize() << true << bare + trackbar;
        // The well is as wide as the fields.
        QTest::newRow("square art") << 153 << title << QSize(300, 300) << false << bare + well(149);
        QTest::newRow("wide art") << 153 << title << QSize(320, 180) << true
                                  << bare + well(84) + trackbar;
        QTest::newRow("tall art stays square")
            << 153 << title << QSize(100, 400) << false << bare + well(149);
    }

    void height()
    {
        QFETCH(int, width);
        QFETCH(Fields, fields);
        QFETCH(QSize, art);
        QFETCH(bool, track);
        QFETCH(int, height);
        const MediaLayout l = mediaLayout(width, fields, art, track, share, share, fieldHeight);
        QCOMPARE(l.height, height);
        QCOMPARE(l.art.isNull(), art.isEmpty());
        QCOMPARE(l.track.isNull(), !track);
        QCOMPARE(l.times.isNull(), !track);
    }

    void rows()
    {
        const MediaLayout l
            = mediaLayout(153, both, QSize(300, 200), true, share, share, fieldHeight);
        for (const QRect& r : { l.title, l.subtitle, l.art }) {
            QCOMPARE(r.left(), 2);
            QCOMPARE(r.right(), 153 - 1 - 2);
        }
        for (const QRect& r : { l.track, l.times }) {
            QCOMPARE(r.left(), 6);
            QCOMPARE(r.right(), 153 - 1 - 6);
        }
        QCOMPARE(l.title.top(), 1);
        QCOMPARE(l.title.height(), 21);
        QCOMPARE(l.subtitle.top(), l.title.bottom() + 1 + 1);
        QCOMPARE(l.art.top(), l.subtitle.bottom() + 1 + 1);
        QCOMPARE(l.buttons.front().top(), l.art.bottom() + 1 + 1);
        QCOMPARE(l.track.top(), l.buttons.front().bottom() + 1 + 6);
        QCOMPARE(l.times.top(), l.track.bottom() + 1 + 2);
        QCOMPARE(l.height, l.times.bottom() + 1 + 2);

        const MediaLayout bare = mediaLayout(153, both, QSize(), false, share, share, fieldHeight);
        QCOMPARE(bare.buttons.front().top(), bare.subtitle.bottom() + 1 + 1);
        QCOMPARE(bare.height, bare.buttons.front().bottom() + 1 + 2);
    }

    void shownFields_data()
    {
        QTest::addColumn<Fields>("fields");
        QTest::addColumn<int>("buttonsTop");
        QTest::newRow("both") << both << 1 + 22 + 22;
        QTest::newRow("title only") << title << 1 + 22;
        QTest::newRow("subtitle only") << Fields { false, true } << 1 + 22;
        QTest::newRow("neither, nor the gap") << Fields { false, false } << 1;
    }

    void shownFields()
    {
        QFETCH(Fields, fields);
        QFETCH(int, buttonsTop);
        const MediaLayout l = mediaLayout(153, fields, QSize(), false, share, share, fieldHeight);
        QCOMPARE(l.title.isNull(), !fields[0]);
        QCOMPARE(l.subtitle.isNull(), !fields[1]);
        QCOMPARE(l.buttons.front().top(), buttonsTop);
        QCOMPARE(l.height, buttonsTop + buttonHeight + 2);
    }

    void buttonsAreEqualAndCentred()
    {
        for (const int width : { 127, 128, 153 }) {
            const MediaLayout l
                = mediaLayout(width, both, QSize(), false, share, share, fieldHeight);
            const int each = l.buttons.front().width();
            for (int i = 0; i < 4; ++i) {
                QCOMPARE(l.buttons[i].width(), each);
                QCOMPARE(l.buttons[i].left(), l.buttons.front().left() + each * i);
            }
            // The odd pixel goes to the left.
            const int left = l.buttons.front().left();
            const int right = width - l.buttons.back().right() - 1;
            QVERIFY(left == right || left == right + 1);
        }
    }

    void buttonsGrowWithTheItem_data()
    {
        QTest::addColumn<int>("width");
        QTest::addColumn<int>("widthShare");
        QTest::addColumn<int>("heightShare");
        QTest::addColumn<QSize>("size");
        // Photon's own, the field being 123 wide.
        QTest::newRow("photon's") << 127 << 75 << 75 << QSize(23, 17);
        QTest::newRow("wider") << 153 << 75 << 75 << QSize(28, 21);
        QTest::newRow("wider still") << 203 << 75 << 75 << QSize(37, 28);
        QTest::newRow("the field's whole width") << 127 << 100 << 100 << QSize(31, 31);
        QTest::newRow("narrow and low") << 127 << 25 << 50 << QSize(8, 4);
    }

    void buttonsGrowWithTheItem()
    {
        QFETCH(int, width);
        QFETCH(int, widthShare);
        QFETCH(int, heightShare);
        QFETCH(QSize, size);
        const MediaLayout l
            = mediaLayout(width, title, QSize(), false, widthShare, heightShare, fieldHeight);
        for (const QRect& button : l.buttons)
            QCOMPARE(button.size(), size);
        QCOMPARE(l.height, l.buttons.front().bottom() + 1 + 2);
    }

    void buttonsStayOnTheItem()
    {
        for (const int width : { 20, 60, 127, 300 }) {
            const MediaLayout l = mediaLayout(width, title, QSize(), false, 100, 100, fieldHeight);
            QVERIFY(l.buttons.front().left() >= 0);
            QVERIFY(l.buttons.back().right() < width);
        }
    }

    void fieldsTakeTheirHeight()
    {
        const MediaLayout l = mediaLayout(153, both, QSize(), false, share, share, 30);
        QCOMPARE(l.title, QRect(2, 1, 149, 30));
        QCOMPARE(l.subtitle, QRect(2, 32, 149, 30));
        QCOMPARE(l.buttons.front().top(), 63);
        QCOMPARE(l.height, 63 + buttonHeight + 2);
    }

    void textAlignment()
    {
        const QRect field(10, 1, 104, 21);
        QCOMPARE(displayTextX(field, 40, MediaAlignment::Left), 12);
        QCOMPARE(displayTextX(field, 40, MediaAlignment::Center), 42);
        QCOMPARE(displayTextX(field, 40, MediaAlignment::Right), 72);
        for (const MediaAlignment alignment :
            { MediaAlignment::Left, MediaAlignment::Center, MediaAlignment::Right })
            QCOMPARE(displayTextX(field, 100, alignment), 12);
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
