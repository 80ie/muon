#include "paint/bevel.h"
#include "palette/palette.h"

#include <QPainter>
#include <QTest>

#include <functional>
#include <utility>
#include <vector>

namespace {

using Painter = std::function<void(QPainter&, const QRect&, Qt::Edge)>;

// With a margin all round, so that a stray pixel outside the rect shows too.
QImage drawn(QSize size, Qt::Edge light, const Painter& paint)
{
    constexpr int margin = 3;
    QImage image(size + QSize(2 * margin, 2 * margin), QImage::Format_RGB32);
    image.fill(Qt::magenta);
    QPainter p(&image);
    paint(p, QRect(QPoint(margin, margin), size), light);
    return image;
}

} // namespace

class BevelTest : public QObject {
    Q_OBJECT

private slots:
    void lightFromTheRightMirrors()
    {
        const Palette palette;
        const std::pair<const char*, Painter> painters[] {
            { "raised",
                [&](QPainter& p, const QRect& r, Qt::Edge light) {
                    paint::raised(p, r, palette, light);
                } },
            { "sunken",
                [&](QPainter& p, const QRect& r, Qt::Edge light) {
                    paint::sunken(p, r, palette, palette.tone(-1), light);
                } },
            { "trough",
                [&](QPainter& p, const QRect& r, Qt::Edge light) {
                    paint::trough(p, r, palette, light);
                } },
            { "bar",
                [&](QPainter& p, const QRect& r, Qt::Edge light) {
                    paint::bar(p, r, palette.fill, light);
                } },
            { "button",
                [&](QPainter& p, const QRect& r, Qt::Edge light) {
                    paint::button(p, r, palette, false, light);
                } },
            { "button down",
                [&](QPainter& p, const QRect& r, Qt::Edge light) {
                    paint::button(p, r, palette, true, light);
                } },
            { "etched",
                [&](QPainter& p, const QRect& r, Qt::Edge light) {
                    paint::etched(p, r, palette, light);
                } },
            { "ticks",
                [&](QPainter& p, const QRect& r, Qt::Edge light) {
                    paint::tick(p, r.topLeft(), palette, light);
                    paint::tick(p, { r.right() - 1, r.top() }, palette, light);
                } },
            { "thumb",
                [&](QPainter& p, const QRect& r, Qt::Edge) { paint::thumb(p, r, palette); } },
        };
        for (const auto& [name, paint] : painters)
            for (QSize size : { QSize(4, 4), QSize(7, 5), QSize(20, 13) }) {
                const QImage left = drawn(size, Qt::LeftEdge, paint);
                QVERIFY2(drawn(size, Qt::RightEdge, paint) == left.flipped(Qt::Horizontal), name);
            }
    }

    void separatorTones_data()
    {
        using paint::SeparatorStyle;
        QTest::addColumn<SeparatorStyle>("style");
        QTest::addColumn<int>("height");
        QTest::addColumn<std::vector<int>>("tones");
        QTest::newRow("channel 0") << SeparatorStyle::Channel << 0 << std::vector<int> { };
        QTest::newRow("channel 1") << SeparatorStyle::Channel << 1 << std::vector { -3 };
        QTest::newRow("channel 2") << SeparatorStyle::Channel << 2 << std::vector { -3, 2 };
        QTest::newRow("channel 3") << SeparatorStyle::Channel << 3 << std::vector { -3, -1, 2 };
        QTest::newRow("channel 5")
            << SeparatorStyle::Channel << 5 << std::vector { -3, -2, -1, 0, 2 };
        QTest::newRow("ridge 1") << SeparatorStyle::Ridge << 1 << std::vector { 2 };
        QTest::newRow("ridge 3") << SeparatorStyle::Ridge << 3 << std::vector { 2, 0, -3 };
        QTest::newRow("ridge 5") << SeparatorStyle::Ridge << 5 << std::vector { 2, 1, 0, -1, -3 };
        QTest::newRow("flat 3") << SeparatorStyle::Flat << 3 << std::vector { 0, 0, 0 };
    }

    void separatorTones()
    {
        QFETCH(paint::SeparatorStyle, style);
        QFETCH(int, height);
        QFETCH(std::vector<int>, tones);
        QCOMPARE(paint::separatorTones(style, height), tones);
    }
};

QTEST_GUILESS_MAIN(BevelTest)
#include "bevel_test.moc"
