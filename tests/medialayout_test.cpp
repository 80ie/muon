#include "widgets/medialayout.h"

#include <QTest>

using namespace std::chrono;

namespace {

constexpr int buttonHeight = 22;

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
        QTest::newRow("bare") << 153 << QSize() << false << 44;
        QTest::newRow("trackbar") << 153 << QSize() << true << 58;
        // The well is as wide as the title, with a gap under it.
        QTest::newRow("square art") << 153 << QSize(300, 300) << false << 44 + 141 + 6;
        QTest::newRow("wide art") << 150 << QSize(320, 180) << true << 58 + 78 + 6;
        QTest::newRow("tall art stays square") << 150 << QSize(100, 400) << false << 44 + 138 + 6;
    }

    void height()
    {
        QFETCH(int, width);
        QFETCH(QSize, art);
        QFETCH(bool, track);
        QFETCH(int, height);
        const MediaLayout l = mediaLayout(width, art, track, buttonHeight);
        QCOMPARE(l.height, height);
        QCOMPARE(l.art.isNull(), art.isEmpty());
        QCOMPARE(l.track.isNull(), !track);
    }

    void sixPixelsInAndApart()
    {
        const MediaLayout l = mediaLayout(153, QSize(300, 200), true, buttonHeight);
        for (const QRect& r : { l.art, l.title, l.track }) {
            QCOMPARE(r.left(), 6);
            QCOMPARE(r.right(), 153 - 1 - 6);
        }
        QCOMPARE(l.art.top(), 0);
        QCOMPARE(l.title.top(), l.art.bottom() + 1 + 6);
        QCOMPARE(l.track.top(), l.title.bottom() + 1 + 4);
        QCOMPARE(l.buttons.front().top(), l.track.bottom() + 1 + 6);
        QCOMPARE(l.height, l.buttons.front().bottom() + 1);

        const MediaLayout bare = mediaLayout(153, QSize(), false, buttonHeight);
        QCOMPARE(bare.title.top(), 0);
        QCOMPARE(bare.buttons.front().top(), bare.title.bottom() + 1 + 6);
    }

    void buttonsSpanTheTitle()
    {
        const MediaLayout l = mediaLayout(153, QSize(), false, buttonHeight);
        QCOMPARE(l.buttons.front().left(), l.title.left());
        QCOMPARE(l.buttons.back().right(), l.title.right());
        for (const QRect& button : l.buttons)
            QVERIFY(std::abs(button.width() - l.buttons.front().width()) <= 1);
    }

    void buttonsTakeTheirHeight()
    {
        const MediaLayout l = mediaLayout(153, QSize(), true, 30);
        for (const QRect& button : l.buttons)
            QCOMPARE(button.height(), 30);
        QCOMPARE(
            l.height, mediaLayout(153, QSize(), true, buttonHeight).height - buttonHeight + 30);
    }

    void track()
    {
        const QRect track = mediaLayout(153, QSize(), true, buttonHeight).track;
        const QRect inside = trackInside(track);
        QCOMPARE(trackFill(track, 60s, 120s), qRound(inside.width() / 2.0));
        QCOMPARE(trackFill(track, 200s, 120s), inside.width());
        QCOMPARE(trackPosition(track, inside.left(), 120s), 0s);
        QCOMPARE(trackPosition(track, inside.left() + inside.width(), 120s), 120s);
        QCOMPARE(trackPosition(track, -50, 120s), 0s);
    }

    void trackStep()
    {
        const QRect track = mediaLayout(153, QSize(), true, buttonHeight).track;
        const int pixels = trackInside(track).width();
        QCOMPARE(::trackStep(track, seconds(pixels), 1), 1000ms);
        QCOMPARE(::trackStep(track, seconds(pixels), 2), 500ms);
        QCOMPARE(::trackStep(track, 1s, 1), 40ms);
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
