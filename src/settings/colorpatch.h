#pragma once

#include <QColor>
#include <QImage>
#include <QPoint>
#include <QSize>
#include <QWidget>

class QComboBox;
struct Palette;

// How Photon's patch lays colors out: the channel across its plane, the one up it, and the one
// along its slider. RGB is red, green and blue; HLS is hue, lightness and saturation.
enum class PatchStyle { Rgb, Hls };

// A place in a patch, each part from 0 to 1.
struct PatchPoint {
    float across = 0;
    float up = 0;
    float slider = 0;

    bool operator==(const PatchPoint&) const = default;
};

QColor patchColor(PatchStyle style, const PatchPoint& point);
// Where `color` lies in a patch of `style`. A grey has no hue, so it keeps `previous`'s.
PatchPoint patchPoint(PatchStyle style, const QColor& color, const PatchPoint& previous = { });
// The point under the pixel `at` of a plane `size` big, the first column and the last row at 0,
// and the pixel of a point.
PatchPoint planePoint(QPoint at, QSize size, float slider);
QPoint planePixel(const PatchPoint& point, QSize size);

// Photon's patch (PtColorPatch): its style, a slider for one channel and a plane for the other two.
class ColorPatch : public QWidget {
    Q_OBJECT

public:
    ColorPatch(const Palette& palette, QWidget* parent = nullptr);

    void setColor(const QColor& color);

signals:
    // The user moved the slider or the plane's point to `color`.
    void picked(const QColor& color);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;

private:
    enum class Part { None, Slider, Plane };

    PatchStyle style() const;
    int areaTop() const;
    // Each with its rim.
    QRect slider() const;
    QRect plane() const;
    void paintSlider(QPainter& p) const;
    void paintPlane(QPainter& p);
    void drag(QPoint at);

    const Palette& m_palette;
    QComboBox* m_style;
    PatchPoint m_point;
    QColor m_color;
    Part m_dragged = Part::None;
    // The plane as last drawn, and the style and slider it was drawn for.
    QImage m_plane;
    PatchStyle m_planeStyle = PatchStyle::Rgb;
    float m_planeSlider = -1;
};
