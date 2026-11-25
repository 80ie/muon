#include "widgets/soundlayout.h"

#include <QTest>

class SoundLayoutTest : public QObject {
    Q_OBJECT

private slots:
    void volume()
    {
        const QRect slider = soundLayout(127, 16).slider;
        for (double v : { 0.0, 0.25, 0.6, 1.0 })
            QVERIFY(std::abs(volumeAt(slider, thumbLeft(slider, v) + thumbSize.width() / 2) - v)
                < 0.01);
        QCOMPARE(volumeAt(slider, 0), 0.0);
        QCOMPARE(volumeAt(slider, 1000), 1.0);
    }

    // Measured on Photon's Volume, a pane 129 wide with its box: the item's x less 1.
    void standsAsPhotons()
    {
        const SoundLayout l = soundLayout(127, 16);
        QCOMPARE(l.height, 22);
        QCOMPARE(l.speaker, QRect(3, 2, 14, 16));
        QCOMPARE(l.slider, QRect(21, 2, 103, 18));
        QCOMPARE(thumbLeft(l.slider, 0), 21);
        QCOMPARE(thumbLeft(l.slider, 1), 113);
        QCOMPARE(l.groove, QRect(25, 8, 95, 5));
    }

    void biggerIconsPushTheSliderRight_data()
    {
        QTest::addColumn<int>("iconSize");
        QTest::addColumn<QRect>("speaker");
        QTest::addColumn<QRect>("slider");
        QTest::addColumn<int>("height");
        QTest::newRow("18") << 18 << QRect(3, 2, 16, 18) << QRect(23, 2, 101, 18) << 22;
        QTest::newRow("24") << 24 << QRect(3, 2, 21, 24) << QRect(28, 5, 96, 18) << 28;
        QTest::newRow("48") << 48 << QRect(3, 2, 42, 48) << QRect(49, 17, 75, 18) << 52;
    }

    void biggerIconsPushTheSliderRight()
    {
        QFETCH(int, iconSize);
        QFETCH(QRect, speaker);
        QFETCH(QRect, slider);
        QFETCH(int, height);
        const SoundLayout l = soundLayout(127, iconSize);
        QCOMPARE(l.speaker, speaker);
        QCOMPARE(l.slider, slider);
        QCOMPARE(l.height, height);
        QCOMPARE(l.slider.right(), soundLayout(127, 16).slider.right());
        QCOMPARE(l.groove.top() - l.slider.top(), 6);
    }

    void sixTicksAcrossTheGroove()
    {
        const SoundLayout l = soundLayout(127, 16);
        QList<int> columns;
        for (int division = 0; division <= tickDivisions; ++division)
            columns.append(tickAt(l, division).x());
        QCOMPARE(columns, QList<int>({ 26, 44, 63, 81, 100, 118 }));
        QCOMPARE(tickAt(l, 0).y(), 17);
    }

    void sliderKeepsItsMargin()
    {
        QCOMPARE(soundLayout(200, 16).slider.right(), 200 - 4);
        QVERIFY(soundLayout(10, 16).slider.width() >= handleSize.width());
    }
};

QTEST_GUILESS_MAIN(SoundLayoutTest)
#include "soundlayout_test.moc"
