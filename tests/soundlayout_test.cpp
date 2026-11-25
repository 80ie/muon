#include "widgets/itemstore.h"
#include "widgets/sound.h"
#include "widgets/soundlayout.h"

#include <QTest>

using namespace Qt::StringLiterals;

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

    void iconSizeComesFromTheStore_data()
    {
        QTest::addColumn<QString>("text");
        QTest::addColumn<int>("size");
        QTest::addColumn<bool>("warns");
        QTest::newRow("least") << u"16"_s << 16 << false;
        QTest::newRow("most") << u"48"_s << 48 << false;
        QTest::newRow("absent") << QString() << 16 << false;
        QTest::newRow("text") << u"big"_s << 16 << true;
        QTest::newRow("too small") << u"15"_s << 16 << true;
        QTest::newRow("too large") << u"49"_s << 16 << true;
    }

    void iconSizeComesFromTheStore()
    {
        QFETCH(QString, text);
        QFETCH(int, size);
        QFETCH(bool, warns);
        const ItemStore store(
            u"sound"_s, text.isNull() ? QVariantMap() : QVariantMap { { u"iconSize"_s, text } });
        if (warns)
            QTest::ignoreMessage(QtWarningMsg, "sound/iconSize: bad value");
        QCOMPARE(readIconSize(store), size);
    }

    void looksComeFromTheStore()
    {
        const ItemStore store(u"sound"_s,
            { { u"iconSize"_s, u"32"_s },
                { u"alsa_output.usb-0d8c.iec958-stereo/name"_s, u"Desk, left"_s },
                { u"alsa_output.pci-0000_00_1f.3.analog-stereo/icon"_s,
                    u"/usr/share/icons/x y/audio.png"_s },
                { u"empty/icon"_s, QString() }, { u"empty/name"_s, QString() },
                { u"half/icon"_s, QString() }, { u"half/name"_s, u"Phones"_s } });
        const std::map<QString, OutputLook> looks {
            { u"alsa_output.usb-0d8c.iec958-stereo"_s, { QString(), u"Desk, left"_s } },
            { u"alsa_output.pci-0000_00_1f.3.analog-stereo"_s,
                { u"/usr/share/icons/x y/audio.png"_s, QString() } },
            { u"half"_s, { QString(), u"Phones"_s } },
        };
        QCOMPARE(readOutputLooks(store), looks);
    }
};

QTEST_GUILESS_MAIN(SoundLayoutTest)
#include "soundlayout_test.moc"
