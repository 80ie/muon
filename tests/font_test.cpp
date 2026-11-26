#include "paint/font.h"

#include <QFontDatabase>
#include <QTest>

using namespace Qt::StringLiterals;

namespace {

QFont fontOf(
    const QString& family, paint::FontQuality quality = paint::FontQuality::Plain, int points = 8)
{
    return paint::font({ family, QString(), quality, points });
}

} // namespace

class FontTest : public QObject {
    Q_OBJECT

private slots:
    void pointsAre96DpiPixels()
    {
        QCOMPARE(fontOf(u"Text"_s, paint::FontQuality::Plain, 8).pixelSize(), 11);
        QCOMPARE(fontOf(u"Text"_s, paint::FontQuality::Plain, 12).pixelSize(), 16);
    }

    void textAndFixedAreTheDesktopsFonts()
    {
        QCOMPARE(fontOf(u"Text"_s).family(),
            QFontDatabase::systemFont(QFontDatabase::GeneralFont).family());
        QCOMPARE(fontOf(u"Fixed"_s).family(),
            QFontDatabase::systemFont(QFontDatabase::FixedFont).family());
        QCOMPARE(fontOf(u"Serif"_s).family(), u"Serif"_s);
    }

    void boldAndItalicStillApply()
    {
        paint::addFonts();
        QFont font = paint::fixedFont();
        font.setBold(true);
        font.setItalic(true);
        const QFontInfo info(font);
        QVERIFY(info.bold());
        QVERIFY(info.italic());
        const QFontInfo chosen(paint::font({ u"PrimaSans BT"_s, u"Bold Oblique"_s }));
        QVERIFY(chosen.bold());
        QVERIFY(chosen.italic());
    }

    void boxesGrowWithTheFont()
    {
        paint::addFonts();
        const QFont photon = paint::textFont();
        QCOMPARE(paint::boxHeight(22, photon, photon), 22);
        QCOMPARE(paint::boxHeight(22, paint::font({ u"PrimaSans BT"_s, { }, { }, 6 }), photon), 22);
        const QFont big = paint::font({ u"PrimaSans BT"_s, { }, { }, 16 });
        QVERIFY(QFontMetrics(big).height() > QFontMetrics(photon).height());
        QCOMPARE(paint::boxHeight(22, big, photon),
            22 + QFontMetrics(big).height() - QFontMetrics(photon).height());
    }

    void unsetPartsAreTheBases()
    {
        paint::addFonts();
        const paint::FontChoice base { u"PrimaSans BT"_s, u"Bold"_s, paint::FontQuality::Smooth,
            10 };
        QCOMPARE(paint::filled({ }, base), base);
        QCOMPARE(paint::filled({ .family = u"PrimaSansMono BT"_s, .points = 12 }, base),
            (paint::FontChoice {
                u"PrimaSansMono BT"_s, u"Bold"_s, paint::FontQuality::Smooth, 12 }));
    }

    void aStyleTheFamilyHasIsKept()
    {
        paint::addFonts();
        const paint::FontChoice base = paint::textChoice();
        QCOMPARE(paint::filled({ .style = u"Bold Oblique"_s }, base).style, u"Bold Oblique"_s);
    }

    void aStyleTheFamilyLacksIsItsRegular()
    {
        paint::addFonts();
        const paint::FontChoice base { u"PrimaSans BT"_s, u"Bold Oblique"_s };
        QCOMPARE(paint::filled({ .family = u"PrimaSansMono BT"_s }, base).style, u"Roman"_s);
        QCOMPARE(paint::filled({ .style = u"Oblique"_s }, paint::fixedChoice()).style, u"Roman"_s);
    }

    void qualityIsHowGlyphsAreDrawn()
    {
        const QFont plain = fontOf(u"Text"_s, paint::FontQuality::Plain);
        QVERIFY(plain.styleStrategy() & QFont::NoAntialias);
        const QFont smooth = fontOf(u"Text"_s, paint::FontQuality::Smooth);
        QVERIFY(smooth.styleStrategy() & QFont::PreferAntialias);
        const QFont desktop = fontOf(u"Text"_s, paint::FontQuality::Desktop);
        QCOMPARE(desktop.styleStrategy(), QFont().styleStrategy());
    }

    void pairsAreNotKerned()
    {
        paint::addFonts();
        for (const QFont& font :
            { paint::textFont(), paint::font({ u"PrimaSans BT"_s, u"Bold"_s }) }) {
            const QFontMetrics metrics(font);
            QCOMPARE(metrics.horizontalAdvance(u"Tu"_s),
                metrics.horizontalAdvance(u"T"_s) + metrics.horizontalAdvance(u"u"_s));
        }
    }

    void textThatFitsIsKept()
    {
        const QFontMetrics metrics((QFont()));
        const QString text = u"Terminal"_s;
        QCOMPARE(paint::elided(text, metrics, metrics.horizontalAdvance(text)), text);
    }

    void cutTextKeepsTheMostThatFits()
    {
        const QFontMetrics metrics((QFont()));
        const QString text = u"A title long enough to run out of room"_s;
        const int width = metrics.horizontalAdvance(text) / 2;
        const QString cut = paint::elided(text, metrics, width);
        QVERIFY(cut.endsWith(u"..."_s));
        QVERIFY(metrics.horizontalAdvance(cut) <= width);
        const qsizetype kept = cut.size() - 3;
        QVERIFY(text.startsWith(cut.first(kept)));
        QVERIFY(metrics.horizontalAdvance(text.first(kept + 1) + u"..."_s) > width);
    }

    void noRoomLeavesTheDots()
    {
        const QFontMetrics metrics((QFont()));
        QCOMPARE(paint::elided(u"Terminal"_s, metrics, 0), u"..."_s);
    }

    void neverSplitsAPair()
    {
        const QFontMetrics metrics((QFont()));
        const QString text = u"a😀b😀c😀d😀e😀f"_s;
        for (int width = 0; width < metrics.horizontalAdvance(text); ++width) {
            const QString cut = paint::elided(text, metrics, width);
            QVERIFY(cut.size() <= 3 || !cut[cut.size() - 4].isHighSurrogate());
        }
    }
};

QTEST_MAIN(FontTest)
#include "font_test.moc"
