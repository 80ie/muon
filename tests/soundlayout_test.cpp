#include "widgets/soundlayout.h"

#include <QTest>

class SoundLayoutTest : public QObject {
    Q_OBJECT

private slots:
    void volume()
    {
        const QRect slider = soundLayout(127).slider;
        for (double v : { 0.0, 0.25, 0.6, 1.0 })
            QVERIFY(std::abs(volumeAt(slider, thumbLeft(slider, v) + thumbSize.width() / 2) - v)
                < 0.01);
        QCOMPARE(volumeAt(slider, 0), 0.0);
        QCOMPARE(volumeAt(slider, 1000), 1.0);
    }

    // Measured on Photon's Volume, a pane 129 wide with its box: the item's x less 1.
    void standsAsPhotons()
    {
        const SoundLayout l = soundLayout(127);
        QCOMPARE(l.height, 22);
        QCOMPARE(l.speaker, QRect(3, 2, 14, 16));
        QCOMPARE(l.slider, QRect(21, 2, 103, 18));
        QCOMPARE(thumbLeft(l.slider, 0), 21);
        QCOMPARE(thumbLeft(l.slider, 1), 113);
        QCOMPARE(l.groove, QRect(25, 8, 95, 5));
    }

    void sixTicksAcrossTheGroove()
    {
        const SoundLayout l = soundLayout(127);
        QList<int> columns;
        for (int division = 0; division <= tickDivisions; ++division)
            columns.append(tickAt(l, division).x());
        QCOMPARE(columns, QList<int>({ 26, 44, 63, 81, 100, 118 }));
        QCOMPARE(tickAt(l, 0).y(), 17);
    }

    void sliderKeepsItsMargin()
    {
        QCOMPARE(soundLayout(200).slider.right(), 200 - 4);
        QVERIFY(soundLayout(10).slider.width() >= handleSize.width());
    }
};

QTEST_GUILESS_MAIN(SoundLayoutTest)
#include "soundlayout_test.moc"
