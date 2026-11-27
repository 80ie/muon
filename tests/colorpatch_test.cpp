#include "settings/colorpatch.h"

#include <QTest>

namespace {

// The plane of Photon's patch, inside its outline.
constexpr QSize planeSize(379, 175);

std::vector<QColor> samples()
{
    std::vector<QColor> colors;
    for (int r = 0; r < 256; r += 15)
        for (int g = 0; g < 256; g += 17)
            for (int b = 0; b < 256; b += 15)
                colors.emplace_back(r, g, b);
    return colors;
}

} // namespace

class ColorPatchTest : public QObject {
    Q_OBJECT

private slots:
    void rgbRunsRedAcrossGreenUpBlueAlong()
    {
        QCOMPARE(patchColor(PatchStyle::Rgb, { 0, 0, 0 }), QColor(0, 0, 0));
        QCOMPARE(patchColor(PatchStyle::Rgb, { 1, 0, 0 }), QColor(255, 0, 0));
        QCOMPARE(patchColor(PatchStyle::Rgb, { 0, 1, 0 }), QColor(0, 255, 0));
        QCOMPARE(patchColor(PatchStyle::Rgb, { 1, 1, 0.4f }), QColor(255, 255, 102));
        QCOMPARE(patchColor(PatchStyle::Rgb, { 0, 0, 1 }), QColor(0, 0, 255));
    }

    void hlsRunsHueAcrossLightnessUpSaturationAlong()
    {
        QCOMPARE(patchColor(PatchStyle::Hls, { 0, 0.5f, 1 }), QColor(255, 0, 0));
        QCOMPARE(patchColor(PatchStyle::Hls, { 1.0f / 3, 0.5f, 1 }), QColor(0, 255, 0));
        QCOMPARE(patchColor(PatchStyle::Hls, { 2.0f / 3, 0.5f, 1 }), QColor(0, 0, 255));
        QCOMPARE(patchColor(PatchStyle::Hls, { 1, 0.5f, 1 }), QColor(255, 0, 0));
        QCOMPARE(patchColor(PatchStyle::Hls, { 0.3f, 1, 1 }), QColor(255, 255, 255));
        QCOMPARE(patchColor(PatchStyle::Hls, { 0.3f, 0, 1 }), QColor(0, 0, 0));
        const QColor grey = patchColor(PatchStyle::Hls, { 0.3f, 0.2f, 0 });
        QCOMPARE(grey, QColor(51, 51, 51));
    }

    void colorsComeBack()
    {
        for (const PatchStyle style : { PatchStyle::Rgb, PatchStyle::Hls })
            for (const QColor& color : samples())
                QCOMPARE(patchColor(style, patchPoint(style, color)), color);
    }

    void greyKeepsItsHue()
    {
        const PatchPoint previous { 0.25f, 0.9f, 0.9f };
        const PatchPoint grey = patchPoint(PatchStyle::Hls, QColor(80, 80, 80), previous);
        QCOMPARE(grey.across, 0.25f);
        QCOMPARE(grey.slider, 0.0f);
    }

    void planeCornersAreTheEnds()
    {
        const PatchPoint topLeft = planePoint({ 0, 0 }, planeSize, 0.5f);
        QCOMPARE(topLeft, (PatchPoint { 0, 1, 0.5f }));
        const PatchPoint bottomRight = planePoint({ 378, 174 }, planeSize, 0.5f);
        QCOMPARE(bottomRight, (PatchPoint { 1, 0, 0.5f }));
        QCOMPARE(planePixel({ 0, 1, 0 }, planeSize), QPoint(0, 0));
        QCOMPARE(planePixel({ 1, 0, 0 }, planeSize), QPoint(378, 174));
        QCOMPARE(planePoint({ -5, 400 }, planeSize, 0), (PatchPoint { 0, 0, 0 }));
    }

    // The plane is wider than a channel has values and shorter than it.
    void everyValueHasItsColumn()
    {
        for (int red = 0; red < 256; ++red) {
            const QPoint at = planePixel(patchPoint(PatchStyle::Rgb, QColor(red, 0, 0)), planeSize);
            QCOMPARE(patchColor(PatchStyle::Rgb, planePoint(at, planeSize, 0)).red(), red);
        }
    }

    void everyRowHasItsValue()
    {
        for (int y = 0; y < planeSize.height(); ++y) {
            const QColor color = patchColor(PatchStyle::Rgb, planePoint({ 0, y }, planeSize, 0));
            QCOMPARE(planePixel(patchPoint(PatchStyle::Rgb, color), planeSize).y(), y);
        }
    }
};

QTEST_GUILESS_MAIN(ColorPatchTest)
#include "colorpatch_test.moc"
