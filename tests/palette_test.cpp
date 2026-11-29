#include "palette/oklab.h"
#include "palette/palette.h"

#include <QRegularExpression>
#include <QSettings>
#include <QTemporaryDir>
#include <QTest>

#include <algorithm>
#include <array>
#include <cmath>

using namespace Qt::StringLiterals;

namespace {

// Spec 8.1: the ramp's OKLab lightness for a face at 0.676.
constexpr std::array specLightness { 0.30, 0.40, 0.50, 0.57, 0.61, 0.645, 0.676, 0.71, 0.77, 0.82,
    0.876, 0.91 };

double lightness(const QColor& color) { return toOklab(color).lightness; }

double chroma(const QColor& color)
{
    const Oklab lab = toOklab(color);
    return std::hypot(lab.a, lab.b);
}

Palette withFace(const QColor& face)
{
    Palette palette;
    palette.face = face;
    return palette;
}

} // namespace

class PaletteTest : public QObject {
    Q_OBJECT

private slots:
    void stockGreysAreFollowedExactly()
    {
        Palette palette;
        palette.followFace();
        QCOMPARE(palette.sunk, QColor(0xc0, 0xc0, 0xc0));
        QCOMPARE(palette.outline, QColor(0x4b, 0x4b, 0x4b));
        QCOMPARE(palette.glyph, QColor(0x60, 0x60, 0x60));
        QCOMPARE(palette.field, QColor(0xf4, 0xf4, 0xf4));
        QCOMPARE(palette.lattice, QColor(0xff, 0xff, 0xff));
    }

    void greysTakeTheFacesHueAndLieInOrder()
    {
        Palette palette = withFace(QColor(0xd0, 0xc0, 0xa8));
        palette.followFace();
        const Oklab face = toOklab(palette.face);
        for (const Grey& grey : greys) {
            const Oklab lab = toOklab(palette.*grey.color);
            if (std::hypot(lab.a, lab.b) > 0.01)
                QVERIFY(lab.a * face.a + lab.b * face.b
                    > 0.98 * std::hypot(lab.a, lab.b) * std::hypot(face.a, face.b));
        }
        const std::array order { palette.outline, palette.glyph, palette.sunk, palette.face,
            palette.currentDesk, palette.field, palette.lattice };
        for (std::size_t i = 1; i < order.size(); ++i)
            QVERIFY(lightness(order[i - 1]) < lightness(order[i]));
        QVERIFY(lightness(palette.glyph) < lightness(palette.desk));
        QVERIFY(lightness(palette.desk) < lightness(palette.face));
    }

    void toneZeroIsFace_data()
    {
        QTest::addColumn<QColor>("face");
        QTest::newRow("stock") << QColor(0xa2, 0x94, 0x8a);
        QTest::newRow("slate") << QColor(0x33, 0x66, 0x99);
        QTest::newRow("red") << QColor(0xff, 0x00, 0x00);
        QTest::newRow("green") << QColor(0x00, 0xff, 0x00);
        QTest::newRow("white") << QColor(0xff, 0xff, 0xff);
        QTest::newRow("black") << QColor(0x00, 0x00, 0x00);
    }

    void toneZeroIsFace()
    {
        QFETCH(QColor, face);
        QCOMPARE(withFace(face).tone(0), face);
    }

    void lightnessRises_data()
    {
        QTest::addColumn<QColor>("face");
        QTest::newRow("stock") << QColor(0xa2, 0x94, 0x8a);
        QTest::newRow("slate") << QColor(0x33, 0x66, 0x99);
        QTest::newRow("red") << QColor(0xff, 0x00, 0x00);
    }

    void lightnessRises()
    {
        QFETCH(QColor, face);
        const Palette palette = withFace(face);
        for (int tone = darkestTone + 1; tone <= lightestTone; ++tone)
            QVERIFY2(lightness(palette.tone(tone)) > lightness(palette.tone(tone - 1)),
                qPrintable(QString::number(tone)));
    }

    // The saturated faces leave sRGB at some tones, and lightness has to survive the way back in.
    void lightnessFollowsSpec_data()
    {
        QTest::addColumn<QColor>("face");
        QTest::newRow("stock") << QColor(0xa2, 0x94, 0x8a);
        QTest::newRow("red") << QColor(0xff, 0x00, 0x00);
        QTest::newRow("green") << QColor(0x00, 0xff, 0x00);
        QTest::newRow("blue") << QColor(0x00, 0x00, 0xff);
        QTest::newRow("magenta") << QColor(0xff, 0x00, 0xff);
    }

    void lightnessFollowsSpec()
    {
        QFETCH(QColor, face);
        const Palette palette = withFace(face);
        for (int tone = darkestTone; tone <= lightestTone; ++tone) {
            const double offset = specLightness[tone - darkestTone] - 0.676;
            const double expected = std::clamp(lightness(face) + offset, 0.0, 1.0);
            QVERIFY2(std::abs(lightness(palette.tone(tone)) - expected) < 0.003,
                qPrintable(QString::number(tone)));
        }
    }

    void overridesWin()
    {
        const Palette plain;
        Palette palette;
        palette.overrides[-2] = QColor(0x12, 0x34, 0x56);
        for (int tone = darkestTone; tone <= lightestTone; ++tone)
            QCOMPARE(palette.tone(tone), tone == -2 ? QColor(0x12, 0x34, 0x56) : plain.tone(tone));
    }

    void chromeFollowsRoles_data()
    {
        QTest::addColumn<int>("tone");
        QTest::addColumn<QColor>("role");
        QTest::newRow("chrome_bg") << -2 << QColor(0x30, 0x15, 0x04);
        QTest::newRow("chrome_bg_lift") << -1 << QColor(0x48, 0x1f, 0x06);
        QTest::newRow("chrome_alert") << 0 << QColor(0x78, 0x34, 0x0a);
        QTest::newRow("chrome_glow") << 1 << QColor(0xe4, 0x74, 0x34);
    }

    void chromeFollowsRoles()
    {
        QFETCH(int, tone);
        QFETCH(QColor, role);
        Palette palette;
        palette.chrome = QColor(0x78, 0x34, 0x0a);
        const QColor chrome = palette.chromeTone(tone);
        for (const auto channel : { &QColor::red, &QColor::green, &QColor::blue })
            QVERIFY2(
                std::abs((chrome.*channel)() - (role.*channel)()) <= 6, qPrintable(chrome.name()));
    }

    void zeroContrastIsFlat()
    {
        Palette palette;
        palette.contrast = 0;
        for (int tone = darkestTone; tone <= lightestTone; ++tone)
            QCOMPARE(palette.tone(tone), palette.face);
    }

    void chromaScalesTheRamp_data()
    {
        QTest::addColumn<double>("factor");
        QTest::newRow("less") << 0.5;
        QTest::newRow("more") << 1.5;
    }

    void chromaScalesTheRamp()
    {
        QFETCH(double, factor);
        const Palette plain = withFace(QColor(0x6a, 0x7a, 0x99));
        Palette palette = plain;
        palette.chroma = factor;
        for (int tone = darkestTone; tone <= lightestTone; ++tone) {
            const QColor scaled = palette.tone(tone);
            const QColor original = plain.tone(tone);
            QVERIFY2(std::abs(chroma(scaled) - factor * chroma(original)) < 0.004,
                qPrintable(QString::number(tone)));
            QVERIFY2(std::abs(lightness(scaled) - lightness(original)) < 0.003,
                qPrintable(QString::number(tone)));
        }
    }

    void zeroChromaIsGrey()
    {
        Palette palette = withFace(QColor(0x33, 0x66, 0x99));
        palette.chroma = 0;
        for (int tone = darkestTone; tone <= lightestTone; ++tone)
            QVERIFY2(chroma(palette.tone(tone)) < 0.002, qPrintable(QString::number(tone)));
    }

    void mixHalvesLightness()
    {
        const QColor light(0xe0, 0xd8, 0xc0);
        const QColor dark(0x20, 0x28, 0x40);
        QCOMPARE(mix(light, dark, 0), light);
        QCOMPARE(mix(light, dark, 1), dark);
        const double halfway = (lightness(light) + lightness(dark)) / 2;
        QVERIFY(std::abs(lightness(mix(light, dark, 0.5)) - halfway) < 0.003);
    }

    void selectionInkStandsOut_data()
    {
        QTest::addColumn<QColor>("face");
        QTest::addColumn<QColor>("ink");
        QTest::addColumn<QColor>("selection");
        QTest::addColumn<QString>("expected");
        const Palette stock;
        const QColor dark(0x3a, 0x34, 0x30);
        const QColor light(0xe8, 0xe0, 0xd4);
        QTest::newRow("stock") << stock.face << stock.ink << stock.selection << u"lightest"_s;
        QTest::newRow("light selection") << stock.face << stock.ink << light << u"ink"_s;
        QTest::newRow("dark face") << dark << light << stock.selection << u"ink"_s;
        QTest::newRow("dark face, light selection") << dark << light << light << u"darkest"_s;
    }

    void selectionInkStandsOut()
    {
        QFETCH(QColor, face);
        QFETCH(QColor, ink);
        QFETCH(QColor, selection);
        QFETCH(QString, expected);
        Palette palette = withFace(face);
        palette.ink = ink;
        palette.selection = selection;
        const QColor wanted = expected == u"ink" ? ink
            : expected == u"lightest"            ? palette.tone(lightestTone)
                                                 : palette.tone(darkestTone);
        QCOMPARE(palette.selectionInk(), wanted);
    }

    void chromaLeavesOverrides()
    {
        Palette palette;
        palette.overrides[3] = QColor(0x12, 0x34, 0x56);
        palette.chroma = 0;
        QCOMPARE(palette.tone(3), QColor(0x12, 0x34, 0x56));
    }

    void fileWithoutChromaHasOne()
    {
        const QTemporaryDir dir;
        const QString path = dir.filePath("palette.ini");
        QVERIFY(savePalette(Palette(), path));
        QSettings(path, QSettings::IniFormat).remove("palette/chroma");
        const std::optional<Palette> loaded = loadPalette(path);
        QVERIFY(loaded);
        QCOMPARE(loaded->chroma, 1.0);
    }

    void fileWithoutDimHasHalf()
    {
        const QTemporaryDir dir;
        const QString path = dir.filePath("palette.ini");
        QVERIFY(savePalette(Palette(), path));
        QSettings(path, QSettings::IniFormat).remove("palette/dim");
        const std::optional<Palette> loaded = loadPalette(path);
        QVERIFY(loaded);
        QCOMPARE(loaded->dim, 0.5);
    }

    void contrastFollowsWcag()
    {
        QCOMPARE(contrast(Qt::black, Qt::white), 21.0);
        QCOMPARE(contrast(QColor(0x5c, 0x8b, 0xdf), QColor(0x5c, 0x8b, 0xdf)), 1.0);
        QCOMPARE(contrast(Qt::white, QColor(0x5c, 0x8b, 0xdf)),
            contrast(QColor(0x5c, 0x8b, 0xdf), Qt::white));
        QVERIFY(std::abs(contrast(Qt::white, QColor(0x5c, 0x8b, 0xdf)) - 3.38) < 0.01);
    }

    void dimPastOneIsBad()
    {
        const QTemporaryDir dir;
        const QString path = dir.filePath("palette.ini");
        QVERIFY(savePalette(Palette(), path));
        QSettings(path, QSettings::IniFormat).setValue("palette/dim", 1.5);
        QTest::ignoreMessage(QtWarningMsg, QRegularExpression("bad or missing palette/dim"));
        QVERIFY(!loadPalette(path));
    }

    void fileWithButtonTonesLoads()
    {
        const QTemporaryDir dir;
        const QString path = dir.filePath("palette.ini");
        QVERIFY(savePalette(Palette(), path));
        QSettings(path, QSettings::IniFormat).setValue("palette/button_top", 3);
        QSettings(path, QSettings::IniFormat).setValue("palette/button_bottom", 99);
        const std::optional<Palette> loaded = loadPalette(path);
        QVERIFY(loaded);
        QVERIFY(*loaded == Palette());
    }

    void fileWithoutBasesHasTheDefaults()
    {
        const QTemporaryDir dir;
        const QString path = dir.filePath("palette.ini");
        QVERIFY(savePalette(Palette(), path));
        QSettings ini(path, QSettings::IniFormat);
        for (const char* key : { "sunk", "outline", "glyph", "field", "active", "balloon", "desk",
                 "current_desk", "window", "lattice", "title", "edge", "button", "bevel" })
            ini.remove(QString("palette/") + key);
        ini.sync();
        const std::optional<Palette> loaded = loadPalette(path);
        QVERIFY(loaded);
        QVERIFY(*loaded == Palette());
    }

    void deskComesFromAnOlderFile()
    {
        const QTemporaryDir dir;
        const QString path = dir.filePath("palette.ini");
        QVERIFY(savePalette(Palette(), path));
        QSettings ini(path, QSettings::IniFormat);
        ini.remove("palette/desk");
        ini.setValue("palette/pager_desk", "#5c300e");
        ini.sync();
        const std::optional<Palette> loaded = loadPalette(path);
        QVERIFY(loaded);
        QCOMPARE(loaded->desk, QColor(0x5c, 0x30, 0x0e));
    }

    void shadeOffTheScaleIsBad_data()
    {
        QTest::addColumn<QString>("key");
        QTest::addColumn<int>("amount");
        QTest::newRow("negative edge") << u"edge"_s << -1;
        QTest::newRow("huge button") << u"button"_s << mostShade + 1;
        QTest::newRow("huge bevel") << u"bevel"_s << mostShade + 1;
    }

    void shadeOffTheScaleIsBad()
    {
        QFETCH(QString, key);
        QFETCH(int, amount);
        const QTemporaryDir dir;
        const QString path = dir.filePath("palette.ini");
        QVERIFY(savePalette(Palette(), path));
        QSettings(path, QSettings::IniFormat).setValue("palette/" + key, amount);
        QTest::ignoreMessage(QtWarningMsg, QRegularExpression("bad or missing palette/" + key));
        QVERIFY(!loadPalette(path));
    }

    void shadeMovesEveryChannelAndStopsAtTheEnds()
    {
        const QColor base(0xd8, 0x20, 0x80);
        QCOMPARE(shade(base, 0x20), QColor(0xf8, 0x40, 0xa0));
        QCOMPARE(shade(base, -0x30), QColor(0xa8, 0x00, 0x50));
        QCOMPARE(shade(base, 50), QColor(0xff, 0x52, 0xb2));
        QCOMPARE(shade(base, -50), QColor(0xa6, 0x00, 0x4e));
        QCOMPARE(shade(base, 0), base);
    }

    void iniRoundTrip()
    {
        Palette palette;
        palette.face = QColor(0x33, 0x66, 0x99);
        palette.contrast = 0.85;
        palette.chroma = 0.4;
        palette.ink = QColor(0x10, 0x10, 0x10);
        palette.fill = QColor(0x20, 0x40, 0x60);
        palette.selection = QColor(0xc0, 0x30, 0x30);
        palette.sunk = QColor(0x01, 0x02, 0x03);
        palette.outline = QColor(0x11, 0x12, 0x13);
        palette.glyph = QColor(0x21, 0x22, 0x23);
        palette.field = QColor(0x31, 0x32, 0x33);
        palette.active = QColor(0x41, 0x42, 0x43);
        palette.balloon = QColor(0x51, 0x52, 0x53);
        palette.desk = QColor(0x40, 0x20, 0x10);
        palette.currentDesk = QColor(0x61, 0x62, 0x63);
        palette.window = QColor(0x71, 0x72, 0x73);
        palette.lattice = QColor(0x81, 0x82, 0x83);
        palette.chrome = QColor(0x50, 0x30, 0x60);
        palette.title = QColor(0xe1, 0xe2, 0xe3);
        palette.edge = 33;
        palette.button = 7;
        palette.bevel = 29;
        palette.dim = 0.3;
        palette.overrides = { { -2, QColor(0x8c, 0x80, 0x78) }, { 3, QColor(0xfe, 0xfe, 0xfe) } };

        const QTemporaryDir dir;
        const QString path = dir.filePath("palette.ini");
        QVERIFY(savePalette(palette, path));
        const std::optional<Palette> loaded = loadPalette(path);
        QVERIFY(loaded);
        QVERIFY(*loaded == palette);
    }
};

QTEST_GUILESS_MAIN(PaletteTest)
#include "palette_test.moc"
