#include "paint/bevel.h"
#include "palette/palette.h"

#include <QPainter>
#include <QTest>

#include <functional>

namespace {

// A separator `height` rows tall on a ground of marked rows above and below, read as a letter per
// pixel, a row to a word: outline, dark, sunk, or the ground.
QString separatorRows(int height)
{
    const Palette palette;
    const QColor ground(1, 2, 3);
    QImage image(2, height + 2, QImage::Format_RGB32);
    image.fill(ground);
    QPainter p(&image);
    paint::separator(p, QRect(0, 1, 2, height), palette);
    p.end();

    const QHash<QRgb, QChar> letters { { palette.outline.rgb(), u'o' },
        { shade(palette.sunk, -palette.edge).rgb(), u'd' }, { palette.sunk.rgb(), u's' },
        { ground.rgb(), u'.' } };
    QStringList rows;
    for (int y = 0; y < image.height(); ++y)
        rows.append(QString(letters.value(image.pixel(0, y))) + letters.value(image.pixel(1, y)));
    return rows.join(u' ');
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

} // namespace

class BevelTest : public QObject {
    Q_OBJECT

private slots:
    void separatorKeepsToItsTopRows_data()
    {
        QTest::addColumn<int>("height");
        QTest::addColumn<QString>("rows");
        QTest::newRow("none") << 0 << ".. ..";
        QTest::newRow("outline") << 1 << ".. oo ..";
        QTest::newRow("shadow") << 2 << ".. oo dd ..";
        QTest::newRow("both outlines") << 3 << ".. oo dd oo ..";
        QTest::newRow("room") << 5 << ".. oo dd ds ds oo ..";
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
        QCOMPARE(QColor(raised.pixel(4, 3)), shade(palette.face, palette.button));
        QCOMPARE(QColor(raised.pixel(4, 5)), shade(palette.face, -palette.button));
        QCOMPARE(QColor(pressed.pixel(4, 3)), shade(palette.face, -palette.button));
    }

    void separatorKeepsToItsTopRows()
    {
        QFETCH(int, height);
        QFETCH(QString, rows);
        QCOMPARE(separatorRows(height), rows);
    }
};

QTEST_GUILESS_MAIN(BevelTest)
#include "bevel_test.moc"
