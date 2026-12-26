#include "paint/bevel.h"
#include "paint/font.h"
#include "paint/side.h"
#include "paint/titlebar.h"
#include "palette/palette.h"

#include <QPainter>
#include <QTest>

#include <functional>

using namespace Qt::StringLiterals;

namespace {

// A separator `height` rows tall on a shelf at `side`, on a ground of marked rows above and below,
// read as a letter per pixel, a row to a word: outline, dark, sunk, or the ground.
QString separatorRows(int height, Qt::Edge side)
{
    const Palette palette;
    const QColor ground(1, 2, 3);
    QImage image(2, height + 2, QImage::Format_RGB32);
    image.fill(ground);
    QPainter p(&image);
    paint::separator(p, QRect(0, 1, 2, height), palette, side);
    p.end();

    const QHash<QRgb, QChar> letters { { palette.outline.rgb(), u'o' },
        { shade(palette.sunk, -palette.edge).rgb(), u'd' }, { palette.sunk.rgb(), u's' },
        { ground.rgb(), u'.' } };
    QStringList rows;
    for (int y = 0; y < image.height(); ++y)
        rows.append(QString(letters.value(image.pixel(0, y))) + letters.value(image.pixel(1, y)));
    return rows.join(u' ');
}

// The image with x and y exchanged.
QImage transposed(const QImage& image)
{
    return image.transformed(QTransform(0, 1, 1, 0, 0, 0)).convertToFormat(image.format());
}

// `paint` on a 9x9 image of `ground`.
QImage painted(const std::function<void(QPainter&, const QRect&, const Palette&)>& paint,
    const Palette& palette, const QColor& ground)
{
    QImage image(9, 9, QImage::Format_RGB32);
    image.fill(ground);
    QPainter p(&image);
    paint(p, image.rect(), palette);
    return image;
}

// What a 16-bit screen shows of an 8-bit channel with `bits` bits kept.
int shown(int value, int bits)
{
    const int kept = value >> (8 - bits);
    return kept << (8 - bits) | kept >> (2 * bits - 8);
}

} // namespace

class BevelTest : public QObject {
    Q_OBJECT

private slots:
    void initTestCase() { paint::addFonts(); }

    void separatorKeepsToItsTopRows_data()
    {
        QTest::addColumn<int>("height");
        QTest::addColumn<Qt::Edge>("side");
        QTest::addColumn<QString>("rows");
        QTest::newRow("none") << 0 << Qt::RightEdge << ".. ..";
        QTest::newRow("outline") << 1 << Qt::RightEdge << ".. oo ..";
        QTest::newRow("shadow") << 2 << Qt::RightEdge << ".. oo dd ..";
        QTest::newRow("both outlines") << 3 << Qt::RightEdge << ".. oo dd oo ..";
        QTest::newRow("room") << 5 << Qt::RightEdge << ".. oo dd ds ds oo ..";
        QTest::newRow("room, left shelf") << 5 << Qt::LeftEdge << ".. oo dd sd sd oo ..";
    }

    void aRowsSeparatorIsAColumnsTransposed_data()
    {
        QTest::addColumn<Qt::Edge>("row");
        QTest::addColumn<Qt::Edge>("column");
        QTest::newRow("bottom is right") << Qt::BottomEdge << Qt::RightEdge;
        QTest::newRow("top is left") << Qt::TopEdge << Qt::LeftEdge;
    }

    void aRowsSeparatorIsAColumnsTransposed()
    {
        QFETCH(Qt::Edge, row);
        QFETCH(Qt::Edge, column);
        const Palette palette;
        const auto separator = [&palette](Qt::Edge side, QSize size, const QRect& r) {
            QImage image(size, QImage::Format_RGB32);
            image.fill(Qt::red);
            QPainter p(&image);
            paint::separator(p, r, palette, side);
            p.end();
            return image;
        };
        QCOMPARE(separator(row, { 12, 9 }, { 2, 1, 7, 6 }),
            transposed(separator(column, { 9, 12 }, { 1, 2, 6, 7 })));
    }

    // Row 0 is the desktop's outline of a bottom shelf's ridge, column 0 that of a side shelf's,
    // or the last row and column. The bottom right is taskbar.png's x 889 to 894, y 737 to 742.
    void aSideShelfsRidgeTurnsIntoTheOther_data()
    {
        QTest::addColumn<Qt::Edge>("side");
        QTest::addColumn<Qt::Edge>("end");
        QTest::addColumn<QString>("rows");
        QTest::newRow("bottom right")
            << Qt::RightEdge << Qt::BottomEdge << u"olffdo ffffdo ffffdo ffffdo dddddo oooooo"_s;
        QTest::newRow("bottom left")
            << Qt::LeftEdge << Qt::BottomEdge << u"olffdo olffff olffff olffff oddddd oooooo"_s;
        QTest::newRow("top right")
            << Qt::RightEdge << Qt::TopEdge << u"oooooo lllllo ffffdo ffffdo ffffdo olffdo"_s;
        QTest::newRow("top left") << Qt::LeftEdge << Qt::TopEdge
                                  << u"oooooo olllll olffff olffff olffff olffdo"_s;
    }

    void aSideShelfsRidgeTurnsIntoTheOther()
    {
        QFETCH(Qt::Edge, side);
        QFETCH(Qt::Edge, end);
        const Palette palette;
        constexpr int length = 10;
        QImage image(paint::frameWidth, length, QImage::Format_RGB32);
        QPainter p(&image);
        paint::frame(p, image.rect(), palette, Qt::Vertical);
        const QRect square = strip(image.rect(), end, paint::frameWidth);
        paint::mitre(p, square, palette, side, end);
        p.end();
        const QHash<QRgb, QChar> letters { { palette.outline.rgb(), u'o' },
            { shade(palette.face, palette.edge).rgb(), u'l' },
            { shade(palette.face, -palette.edge).rgb(), u'd' }, { palette.face.rgb(), u'f' } };
        QStringList rows;
        for (int y = square.top(); y <= square.bottom(); ++y) {
            QString row;
            for (int x = 0; x < image.width(); ++x)
                row.append(letters.value(image.pixel(x, y), u'?'));
            rows.append(row);
        }
        QTEST(rows.join(u' '), "rows");
    }

    void ruleIsDarkTowardTheUpperLeft_data()
    {
        QTest::addColumn<Qt::Orientation>("orientation");
        QTest::addColumn<QPoint>("step");
        QTest::newRow("lying") << Qt::Horizontal << QPoint(0, 1);
        QTest::newRow("standing") << Qt::Vertical << QPoint(1, 0);
    }

    void ruleIsDarkTowardTheUpperLeft()
    {
        QFETCH(Qt::Orientation, orientation);
        QFETCH(QPoint, step);
        const Palette palette;
        QImage image(paint::ruleHeight, paint::ruleHeight, QImage::Format_RGB32);
        QPainter p(&image);
        paint::rule(p, image.rect(), palette, orientation);
        p.end();
        QCOMPARE(image.pixel(QPoint()), palette.tone(-4).rgb());
        QCOMPARE(image.pixel(step), palette.tone(-3).rgb());
        QCOMPARE(image.pixel(step * 2), palette.tone(2).rgb());
    }

    void aTallTitlebarCentresWhatAShortOneHolds()
    {
        const Palette palette;
        const auto painted = [&palette](int height) {
            QImage image(60, height, QImage::Format_RGB32);
            image.fill(palette.face);
            QPainter p(&image);
            paint::titlebar(p, image.rect(), palette, u"ab"_s, paint::textFont(), true);
            p.end();
            return image;
        };
        const QImage low = painted(paint::titlebarHeight);
        const QImage tall = painted(paint::titlebarHeight + 20);
        const QRect middle(1, 1, 58, paint::titlebarHeight - 2);
        QCOMPARE(tall.copy(middle.translated(0, 10)), low.copy(middle));
        QCOMPARE(tall.pixel(1, 1), low.pixel(1, 1));
        QCOMPARE(tall.pixel(1, tall.height() - 2), low.pixel(1, low.height() - 2));
    }

    void textFieldGoesOutsideIn()
    {
        const Palette palette;
        const QColor ground(0x80, 0x80, 0x80);
        const QImage image = painted(paint::textField, palette, ground);
        const auto at = [&image](int x, int y) { return QColor(image.pixel(x, y)); };
        // The etch leaves the top-right and bottom-left corners alone.
        QCOMPARE(at(8, 0), ground);
        QCOMPARE(at(0, 8), ground);
        QVERIFY(at(0, 0).lightness() < ground.lightness());
        QVERIFY(at(8, 8).lightness() > ground.lightness());
        QCOMPARE(at(1, 1), palette.outline);
        QCOMPARE(at(7, 7), palette.outline);
        // The bevel is on the top and left only.
        QCOMPARE(at(2, 2), shade(palette.field, -palette.edge));
        QCOMPARE(at(4, 2), shade(palette.field, -palette.edge));
        QCOMPARE(at(2, 4), shade(palette.field, -palette.edge));
        QCOMPARE(at(3, 3), palette.field);
        QCOMPARE(at(6, 3), palette.field);
        QCOMPARE(at(6, 6), palette.field);
    }

    void etchedButtonTurnsOverWhenDown()
    {
        const Palette palette;
        const QColor ground(0x80, 0x80, 0x80);
        const auto up = [](QPainter& p, const QRect& r, const Palette& palette) {
            paint::etchedButton(p, r, palette, false);
        };
        const auto down = [](QPainter& p, const QRect& r, const Palette& palette) {
            paint::etchedButton(p, r, palette, true);
        };
        const QImage raised = painted(up, palette, ground);
        const QImage pressed = painted(down, palette, ground);
        const QColor lit = shade(palette.face, palette.bevel);
        const QColor shaded = shade(palette.face, -palette.bevel);
        QCOMPARE(QColor(raised.pixel(1, 1)), palette.outline);
        QCOMPARE(QColor(raised.pixel(3, 2)), lit);
        QCOMPARE(QColor(raised.pixel(4, 6)), shaded);
        QCOMPARE(QColor(pressed.pixel(3, 2)), shaded);
        QCOMPARE(QColor(pressed.pixel(4, 6)), lit);
        // The face runs from light at the top to dark at the bottom, and back when down.
        QVERIFY(QColor(raised.pixel(4, 3)).red() > QColor(raised.pixel(4, 5)).red());
        QVERIFY(QColor(pressed.pixel(4, 3)).red() < QColor(pressed.pixel(4, 5)).red());
    }

    // The red and green of Photon's Volume thumb, measured on its screenshot, so that the rows
    // are those of its gradient, whose steps are not even.
    void thumbFaceIsPhotonsGradient()
    {
        const Palette palette;
        QImage image(11, 18, QImage::Format_RGB32);
        image.fill(palette.face);
        QPainter p(&image);
        paint::thumb(p, image.rect(), palette);
        p.end();
        const int red[] { 0xef, 0xef, 0xef, 0xe7, 0xe7, 0xde, 0xde, 0xde, 0xd6, 0xd6, 0xd6, 0xce,
            0xc6 };
        const int green[] { 0xef, 0xeb, 0xeb, 0xe7, 0xe3, 0xdf, 0xdf, 0xdb, 0xd7, 0xd3, 0xd3, 0xcf,
            0xc7 };
        for (int row = 0; row < 13; ++row) {
            const QColor face(image.pixel(5, 2 + row));
            QCOMPARE(shown(face.red(), 5), red[row]);
            QCOMPARE(shown(face.green(), 6), green[row]);
        }
    }

    // The red and green of the Desktop strip's gradient, measured on settings-overview.png.
    void stripGradientIsPhotonsRows()
    {
        const Palette palette;
        QImage image(4, paint::stripHeight, QImage::Format_RGB32);
        image.fill(palette.face);
        QPainter p(&image);
        paint::strip(p, image.rect(), palette);
        p.end();
        const int red[] { 0xc6, 0xc6, 0xc6, 0xce, 0xce, 0xce, 0xd6, 0xd6, 0xd6, 0xde, 0xde, 0xde,
            0xde, 0xe7, 0xe7, 0xe7, 0xef };
        const int green[] { 0xc3, 0xc7, 0xc7, 0xcb, 0xcf, 0xcf, 0xd3, 0xd3, 0xd7, 0xdb, 0xdb, 0xdf,
            0xdf, 0xe3, 0xe3, 0xe7, 0xeb };
        for (int row = 0; row < 17; ++row) {
            const QColor face(image.pixel(1, row));
            QCOMPARE(shown(face.red(), 5), red[row]);
            QCOMPARE(shown(face.green(), 6), green[row]);
        }
    }

    // The rows of the CD Player's button, which the wiki's gradient reproduces.
    void gradientRunsPhotonsRows()
    {
        QImage image(1, 11, QImage::Format_RGB32);
        QPainter p(&image);
        paint::gradient(p, image.rect(), QColor(0xec, 0xec, 0xec), QColor(0xc4, 0xc4, 0xc4));
        p.end();
        const int rows[] { 0xeb, 0xe7, 0xe3, 0xe0, 0xdc, 0xd8, 0xd5, 0xd1, 0xcd, 0xca, 0xc3 };
        for (int row = 0; row < 11; ++row)
            QCOMPARE(QColor(image.pixel(0, row)).red(), rows[row]);
    }

    // Dark above or left of light, on any ground.
    void dividerIsDarkThenLight()
    {
        const Palette palette;
        const QColor dark = shade(palette.face, -palette.button);
        const QColor light = shade(palette.face, palette.button);
        const QImage across = painted(
            [](QPainter& p, const QRect&, const Palette& palette) {
                paint::divider(p, QRect(1, 1, 7, 2), palette, Qt::Horizontal);
            },
            palette, Qt::black);
        QCOMPARE(across.pixelColor(4, 0), QColor(Qt::black));
        QCOMPARE(across.pixelColor(4, 1), dark);
        QCOMPARE(across.pixelColor(4, 2), light);
        QCOMPARE(across.pixelColor(4, 3), QColor(Qt::black));
        const QImage down = painted(
            [](QPainter& p, const QRect&, const Palette& palette) {
                paint::divider(p, QRect(1, 1, 2, 7), palette, Qt::Vertical);
            },
            palette, Qt::black);
        QCOMPARE(down.pixelColor(1, 4), dark);
        QCOMPARE(down.pixelColor(2, 4), light);
        QCOMPARE(down.pixelColor(3, 4), QColor(Qt::black));
    }

    void thumbHasABevelAndAShadow()
    {
        const Palette palette;
        const QColor ground = palette.face;
        QImage image(11, 18, QImage::Format_RGB32);
        image.fill(ground);
        QPainter p(&image);
        paint::thumb(p, image.rect(), palette);
        p.end();
        const auto at = [&image](int x, int y) { return QColor(image.pixel(x, y)); };
        const QColor base = shade(palette.face, thumbLift);
        QCOMPARE(at(0, 0), palette.outline);
        QCOMPARE(at(9, 16), palette.outline);
        // Light on the top and left, dark on the bottom and right, the corners between light.
        QCOMPARE(at(1, 1), shade(base, palette.button));
        QCOMPARE(at(8, 1), shade(base, palette.button));
        QCOMPARE(at(1, 15), shade(base, palette.button));
        QCOMPARE(at(8, 2), shade(base, -palette.button));
        QCOMPARE(at(2, 15), shade(base, -palette.button));
        // The shadow runs along the right and bottom, and not round the other two corners.
        QCOMPARE(at(10, 0), ground);
        QCOMPARE(at(0, 17), ground);
        QVERIFY(at(10, 1).lightness() < ground.lightness());
        QVERIFY(at(1, 17).lightness() < ground.lightness());
        QVERIFY(at(10, 17).lightness() < ground.lightness());
    }

    void grooveHasCapsOnlyBesideItsMiddleRows()
    {
        const Palette palette;
        const QColor ground = palette.face;
        QImage image(9, 5, QImage::Format_RGB32);
        image.fill(ground);
        QPainter p(&image);
        paint::groove(p, image.rect(), palette);
        p.end();
        const auto at = [&image](int x, int y) { return QColor(image.pixel(x, y)); };
        for (int y : { 0, 1, 4 }) {
            QCOMPARE(at(0, y), ground);
            QCOMPARE(at(8, y), ground);
        }
        for (int y : { 2, 3 }) {
            QVERIFY(at(0, y) != ground);
            QCOMPARE(at(0, y), at(8, y));
        }
        QCOMPARE(at(4, 3), palette.outline);
        // Dark above the outline, light below it.
        QVERIFY(at(4, 2).lightness() < at(4, 0).lightness());
        QVERIFY(at(4, 4).lightness() > ground.lightness());
    }

    void separatorKeepsToItsTopRows()
    {
        QFETCH(int, height);
        QFETCH(Qt::Edge, side);
        QFETCH(QString, rows);
        QCOMPARE(separatorRows(height, side), rows);
    }
};

QTEST_MAIN(BevelTest)
#include "bevel_test.moc"
