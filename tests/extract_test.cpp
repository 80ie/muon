#include "palette/extract.h"
#include "palette/oklab.h"

#include <QImage>
#include <QImageReader>
#include <QPainter>
#include <QTemporaryDir>
#include <QTest>

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>

namespace {

const QColor red(0xb0, 0x30, 0x30);
const QColor blue(0x30, 0x50, 0xb0);

double chroma(const QColor& color)
{
    const Oklab c = toOklab(color);
    return std::hypot(c.a, c.b);
}

// In degrees, from 0 to 180.
double hueApart(const QColor& p, const QColor& q)
{
    const Oklab a = toOklab(p);
    const Oklab b = toOklab(q);
    const double turn
        = std::abs(std::atan2(a.b, a.a) - std::atan2(b.b, b.a)) * 180 / std::numbers::pi;
    return turn > 180 ? 360 - turn : turn;
}

double apart(const QColor& p, const QColor& q)
{
    const Oklab a = toOklab(p);
    const Oklab b = toOklab(q);
    return std::hypot(a.lightness - b.lightness, a.a - b.a, a.b - b.b);
}

// A red of the given OKLab chroma, as vivid as the colors of a photograph get.
QColor redOfChroma(double chroma)
{
    constexpr double hue = 0.5;
    return fromOklab({ 0.62, chroma * std::cos(hue), chroma * std::sin(hue) });
}

QImage halves(const QColor& left, const QColor& right)
{
    QImage image(400, 200, QImage::Format_ARGB32);
    image.fill(right);
    QPainter p(&image);
    p.setCompositionMode(QPainter::CompositionMode_Source);
    p.fillRect(0, 0, 200, 200, left);
    return image;
}

// Grey with a ripple of a few levels, so that it does not cluster to one point.
QImage noisyGrey()
{
    QImage image(300, 200, QImage::Format_RGB32);
    for (int y = 0; y < image.height(); ++y)
        for (int x = 0; x < image.width(); ++x) {
            const int level = 0x80 + (x * 7 + y * 13) % 9 - 4;
            image.setPixel(x, y, qRgb(level, level, level));
        }
    return image;
}

// Bands of a quiet ground and a few strong colors, by share.
QImage bands(std::initializer_list<std::pair<QColor, int>> colors)
{
    QImage image(400, 100, QImage::Format_RGB32);
    QPainter p(&image);
    int x = 0;
    for (const auto& [color, width] : colors) {
        p.fillRect(x, 0, width, image.height(), color);
        x += width;
    }
    return image;
}

QImage colorful()
{
    return bands({ { QColor(0xc8, 0xb8, 0xa0), 140 }, { QColor(0x6f, 0xa8, 0xdc), 80 },
        { QColor(0xd0, 0x20, 0x30), 60 }, { QColor(0xe0, 0x80, 0x20), 40 },
        { QColor(0x20, 0x20, 0x20), 40 }, { QColor(0x30, 0xa0, 0x40), 40 } });
}

QImage pattern()
{
    QImage image(640, 360, QImage::Format_RGB32);
    for (int y = 0; y < image.height(); ++y)
        for (int x = 0; x < image.width(); ++x)
            image.setPixel(x, y,
                qRgb((x * 3) % 256, (y * 5 + x) % 256,
                    int(127 + 127 * std::sin(x * 0.05 + y * 0.03))));
    return image;
}

} // namespace

class ExtractTest : public QObject {
    Q_OBJECT

private slots:
    void twoColorsAreFound()
    {
        const std::vector<ImageColor> colors = imageColors(halves(red, blue));
        QVERIFY(colors.size() >= 2);
        for (std::size_t i = 0; i < 2; ++i) {
            QVERIFY(std::abs(colors[i].share - 0.5) < 0.02);
            QVERIFY(std::min(apart(colors[i].color, red), apart(colors[i].color, blue)) < 0.01);
        }
        QVERIFY(apart(colors[0].color, colors[1].color) > 0.2);
    }

    void twoColorsGiveTheirHues()
    {
        const std::vector<Palette> palettes = candidates(imageColors(halves(red, blue)));
        QCOMPARE(palettes.size(), 2);
        for (const Palette& palette : palettes) {
            const bool reddish = hueApart(palette.face, red) < 10;
            QVERIFY(reddish || hueApart(palette.face, blue) < 10);
            QVERIFY2(hueApart(palette.selection, reddish ? blue : red) < 10,
                "the selection comes from the other color");
        }
        QVERIFY(hueApart(palettes[0].face, palettes[1].face) > 90);
    }

    void greysFollowTheFace()
    {
        const std::vector<Palette> palettes = candidates(imageColors(colorful()));
        QVERIFY(!palettes.empty());
        for (const Palette& palette : palettes) {
            Palette followed = palette;
            followed.followFace();
            QCOMPARE(palette, followed);
        }
    }

    void greyGivesOneNeutralCandidate()
    {
        const std::vector<Palette> palettes = candidates(imageColors(noisyGrey()));
        QCOMPARE(palettes.size(), 1);
        QVERIFY(chroma(palettes[0].face) < 0.01);
    }

    void facesLeaveRoomOnBothSides_data()
    {
        QTest::addColumn<QColor>("color");
        QTest::newRow("black") << QColor(0x08, 0x08, 0x08);
        QTest::newRow("white") << QColor(0xfc, 0xfc, 0xfc);
        QTest::newRow("loud green") << QColor(0x00, 0xff, 0x00);
    }

    void facesLeaveRoomOnBothSides()
    {
        QFETCH(QColor, color);
        const std::vector<Palette> palettes = candidates(imageColors(halves(color, color)));
        QCOMPARE(palettes.size(), 1);
        const Palette& palette = palettes[0];
        QVERIFY(toOklab(palette.tone(darkestTone)).lightness > 0.19);
        QVERIFY(toOklab(palette.tone(lightestTone)).lightness < 0.98);
        QVERIFY(chroma(palette.face) < 0.06);
    }

    void aLargeJpegIsDecodedSmaller()
    {
        const QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath("wide.jpg");
        QImage wide(3000, 100, QImage::Format_RGB32);
        wide.fill(red);
        QVERIFY(wide.save(path));
        QImageReader reader(path);
        const QImage image = readBoundedImage(reader);
        QCOMPARE(image.width(), 2560);
        QVERIFY(std::abs(image.height() - 85) <= 1);
    }

    void formatsThatCannotDecodeScaledAreReadWhole()
    {
        const QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath("wide.png");
        QImage wide(3000, 100, QImage::Format_RGB32);
        wide.fill(red);
        QVERIFY(wide.save(path));
        QImageReader reader(path);
        QCOMPARE(readBoundedImage(reader).size(), QSize(3000, 100));
    }

    void facesAreDrawnQuieterThanTheirColors()
    {
        const auto faceChroma = [](double sourceChroma) {
            const QColor color = redOfChroma(sourceChroma);
            const std::vector<Palette> palettes = candidates(imageColors(halves(color, color)));
            return palettes.size() == 1 ? chroma(palettes[0].face) : -1;
        };
        const double muted = faceChroma(0.02);
        const double vivid = faceChroma(0.2);
        QVERIFY2(muted > 0.017, "a muted color keeps nearly all its chroma");
        QVERIFY2(vivid < 0.032, "a vivid one is eased well under the clamp");
        QVERIFY(muted < vivid);
    }

    void facesDifferAtAGlance()
    {
        const std::vector<Palette> palettes = candidates(imageColors(colorful()));
        QVERIFY(palettes.size() >= 3);
        for (std::size_t i = 0; i < palettes.size(); ++i)
            for (std::size_t j = i + 1; j < palettes.size(); ++j) {
                const Oklab p = toOklab(palettes[i].face);
                const Oklab q = toOklab(palettes[j].face);
                QVERIFY(std::hypot(p.a - q.a, p.b - q.b) >= 0.03
                    || std::abs(p.lightness - q.lightness) >= 0.1);
            }
    }

    void selectionsMoveOnBetweenCandidates()
    {
        const std::vector<Palette> palettes = candidates(imageColors(colorful()));
        QVERIFY(palettes.size() >= 3);
        for (std::size_t i = 1; i < palettes.size(); ++i)
            QVERIFY2(hueApart(palettes[i].selection, palettes[i - 1].selection) > 30,
                "each candidate's selection differs in hue from the one before");
    }

    void aStrongColorSurvives()
    {
        const QColor vivid(0xe0, 0x10, 0x60);
        const std::vector<Palette> palettes
            = candidates(imageColors(bands({ { QColor(0x90, 0x90, 0x88), 360 }, { vivid, 40 } })));
        QVERIFY(!palettes.empty());
        QVERIFY(std::ranges::any_of(palettes, [&vivid](const Palette& palette) {
            return std::ranges::any_of(
                std::array { palette.selection, palette.fill }, [&vivid](const QColor& accent) {
                    return chroma(accent) > 0.15 && hueApart(accent, vivid) < 10;
                });
        }));
    }

    void chromeIsAStrongDarkColorOfTheImage()
    {
        const QColor green(0x20, 0xa0, 0x40);
        const std::vector<Palette> palettes = candidates(imageColors(
            bands({ { QColor(0xa0, 0xa0, 0x98), 240 }, { blue, 100 }, { green, 60 } })));
        QVERIFY(!palettes.empty());
        for (const Palette& palette : palettes) {
            const double lightness = toOklab(palette.chrome).lightness;
            QVERIFY(lightness > 0.29 && lightness < 0.43);
            QVERIFY(lightness < toOklab(palette.face).lightness - 0.15);
            QVERIFY(chroma(palette.chrome) > 0.08);
            QVERIFY(hueApart(palette.chrome, blue) < 10 || hueApart(palette.chrome, green) < 10);
        }
    }

    void oneColorKeepsTheStockChromesHue()
    {
        const std::vector<Palette> palettes = candidates(imageColors(halves(red, red)));
        QCOMPARE(palettes.size(), 1);
        QVERIFY(hueApart(palettes[0].chrome, Palette().chrome) < 2);
    }

    void accentsTakeTheImagesHuesAtPhotonsLightnessFromTheFace()
    {
        const std::vector<Palette> palettes = candidates(
            imageColors(bands({ { QColor(0x98, 0x98, 0x98), 240 }, { red, 80 }, { blue, 80 } })));
        const auto grey = std::ranges::find_if(
            palettes, [](const Palette& palette) { return chroma(palette.face) < 0.01; });
        QVERIFY(grey != palettes.end());
        const double face = toOklab(grey->face).lightness;
        const auto check = [&](const QColor& accent, double offset, double limit) {
            QVERIFY(hueApart(accent, red) < 20 || hueApart(accent, blue) < 20);
            QVERIFY(std::abs(toOklab(accent).lightness - (face + offset)) < 0.01);
            QVERIFY(chroma(accent) <= limit + 0.01);
        };
        check(grey->active, 0.085, 0.022);
        check(grey->balloon, 0.099, 0.098);
        check(grey->window, -0.190, 0.166);
    }

    void oneColorKeepsTheStockAccents()
    {
        const std::vector<Palette> palettes = candidates(imageColors(halves(red, red)));
        QCOMPARE(palettes.size(), 1);
        QCOMPARE(palettes[0].active, Palette().active);
        QCOMPARE(palettes[0].balloon, Palette().balloon);
        QCOMPARE(palettes[0].window, Palette().window);
    }

    void textReadsOnItsBackground()
    {
        const QColor ground(0x98, 0x98, 0x98);
        const std::vector<QImage> images {
            colorful(),
            halves(red, red),
            halves(red, blue),
            halves(QColor(0x08, 0x08, 0x10), QColor(0x20, 0x30, 0x60)),
            halves(QColor(0xfc, 0xfc, 0xf0), QColor(0xf0, 0xe8, 0xa0)),
            halves(QColor(0xff, 0xf0, 0x00), QColor(0x00, 0xff, 0xff)),
            halves(QColor(0x90, 0xff, 0x20), QColor(0xff, 0x20, 0xc0)),
            bands({ { ground, 240 }, { red, 80 }, { blue, 80 } }),
        };
        for (const QImage& image : images) {
            const std::vector<Palette> palettes = candidates(imageColors(image));
            QVERIFY(!palettes.empty());
            for (const Palette& p : palettes) {
                QVERIFY2(contrast(p.ink, p.face) >= 4.5, "ink on face");
                QVERIFY2(contrast(p.ink, p.field) >= 4.5, "ink on field");
                QVERIFY2(contrast(p.ink, p.active) >= 4.5, "ink on active");
                QVERIFY2(contrast(p.ink, p.balloon) >= 4.5, "ink on balloon");
                QVERIFY2(contrast(p.dimInk(), p.face) >= 3, "dim ink on face");
                QVERIFY2(contrast(p.selectionInk(), p.selection) >= 4.5, "selection ink");
                QVERIFY2(contrast(p.title, p.chrome) >= 4.5, "title on chrome");
                QVERIFY2(contrast(p.glyph, p.face) >= 3, "glyph on face");
                QVERIFY2(contrast(p.outline, p.face) >= 3, "outline on face");
            }
        }
    }

    void textThatReadsIsLeftAlone()
    {
        const std::vector<Palette> palettes = candidates(imageColors(halves(red, red)));
        QCOMPARE(palettes.size(), 1);
        QCOMPARE(palettes[0].ink, Palette().ink);
        QCOMPARE(palettes[0].dim, Palette().dim);
    }

    void transparentPixelsAreLeftOut()
    {
        const std::vector<ImageColor> colors = imageColors(halves(Qt::transparent, blue));
        QCOMPARE(colors.size(), 1);
        QCOMPARE(colors[0].share, 1.0);
    }

    void sameImageSameColors()
    {
        const QImage image = pattern();
        const std::vector<ImageColor> first = imageColors(image);
        QVERIFY(first.size() > 4);
        QVERIFY(first == imageColors(image.copy()));
        QVERIFY(candidates(first) == candidates(imageColors(image.copy())));
    }
};

QTEST_GUILESS_MAIN(ExtractTest)
#include "extract_test.moc"
