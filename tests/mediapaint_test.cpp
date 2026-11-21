#include "palette/palette.h"
#include "widgets/mediapaint.h"

#include <QPainter>
#include <QTest>

namespace {

// The stop button alone, pressed; its square mark is the one that mirrors onto itself.
QImage pressedStop(Qt::Edge light)
{
    const Palette palette;
    QImage image(29, 21, QImage::Format_RGB32);
    image.fill(Qt::magenta);
    QPainter p(&image);
    const QRect away(-100, -100, 10, 10);
    drawTransport(p, { away, image.rect(), away, away }, palette, light, { true, true, true, true },
        Transport::Stop, false);
    return image;
}

} // namespace

class MediaPaintTest : public QObject {
    Q_OBJECT

private slots:
    void pressedMarkMovesAwayFromTheLight()
    {
        QCOMPARE(pressedStop(Qt::RightEdge), pressedStop(Qt::LeftEdge).flipped(Qt::Horizontal));
    }
};

QTEST_GUILESS_MAIN(MediaPaintTest)
#include "mediapaint_test.moc"
