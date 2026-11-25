#include "paint/bevel.h"
#include "palette/palette.h"

#include <QPainter>
#include <QTest>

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

    void separatorKeepsToItsTopRows()
    {
        QFETCH(int, height);
        QFETCH(QString, rows);
        QCOMPARE(separatorRows(height), rows);
    }
};

QTEST_GUILESS_MAIN(BevelTest)
#include "bevel_test.moc"
