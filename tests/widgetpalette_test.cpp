#include "palette/widgetpalette.h"

#include <QTest>

namespace {

// What a 16-bit screen shows of `color`, as Photon's screenshots do.
QColor onScreen(const QColor& color)
{
    const auto five = [](int value) { return (value >> 3 << 3) | (value >> 5); };
    const auto six = [](int value) { return (value >> 2 << 2) | (value >> 6); };
    return QColor(five(color.red()), six(color.green()), five(color.blue()));
}

} // namespace

class WidgetPaletteTest : public QObject {
    Q_OBJECT

private slots:
    void defaultsAreWhatPhotonsSettingsShow()
    {
        const QPalette p = widgetPalette(Palette());
        QCOMPARE(onScreen(p.color(QPalette::Window)), QColor(0xde, 0xdb, 0xde));
        QCOMPARE(onScreen(p.color(QPalette::Base)), QColor(0xf7, 0xf7, 0xf7));
        QCOMPARE(onScreen(p.color(QPalette::AlternateBase)), QColor(0xef, 0xef, 0xef));
        QCOMPARE(onScreen(p.color(QPalette::Highlight)), QColor(0x9c, 0x9a, 0x84));
        QCOMPARE(onScreen(p.color(QPalette::HighlightedText)), QColor(0xff, 0xff, 0xff));
        QCOMPARE(
            onScreen(p.color(QPalette::Disabled, QPalette::ButtonText)), QColor(0x7b, 0x7d, 0x7b));
        QCOMPARE(onScreen(p.color(QPalette::Shadow)), QColor(0x4a, 0x49, 0x4a));
        QCOMPARE(onScreen(p.color(QPalette::Light)), QColor(0xff, 0xff, 0xff));
        QCOMPARE(onScreen(p.color(QPalette::Dark)), QColor(0xb5, 0xb2, 0xb5));
    }

    void followsThePalette()
    {
        Palette palette;
        palette.face = QColor(0x80, 0x90, 0xa0);
        palette.ink = QColor(0x10, 0x20, 0x30);
        palette.field = QColor(0xe0, 0xe0, 0xd0);
        const QPalette p = widgetPalette(palette);
        QCOMPARE(p.color(QPalette::Button), palette.face);
        QCOMPARE(p.color(QPalette::WindowText), palette.ink);
        QCOMPARE(p.color(QPalette::Base), palette.field);
        QVERIFY(p.color(QPalette::Disabled, QPalette::Text) != palette.ink);
    }
};

QTEST_GUILESS_MAIN(WidgetPaletteTest)
#include "widgetpalette_test.moc"
