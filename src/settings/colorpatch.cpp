#include "settings/colorpatch.h"
#include "paint/bevel.h"
#include "palette/palette.h"
#include "sdk/section.h"

#include <QComboBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>

#include <algorithm>
#include <array>
#include <string_view>

using namespace Qt::StringLiterals;

namespace {

// Photon's sizes, in its pixels.
constexpr int margin = 3;
// The slider and the plane side by side, 5 px under the style's row and 5 px apart.
constexpr int rowToArea = 5;
constexpr int sliderWidth = 15;
constexpr int sliderGap = 5;
// The thumb travels the slider's full height; the slider's rim is in by half the thumb.
constexpr QSize thumbSize(sliderWidth, 11);
constexpr int rimInset = 5;
// The ring round the plane's point, from its top row to its middle one: dark, light, the color.
constexpr std::array<std::string_view, 6> ringRows { "....ddd....", "..ddllldd..", ".dllccclld.",
    ".dlcccccld.", "dlcccccccld", "dlcccccccld" };

float along(int offset, int count)
{
    return float(std::clamp(offset, 0, count - 1)) / float(count - 1);
}

int pixelAlong(float part, int count) { return qRound(part * float(count - 1)); }

QImage planeImage(PatchStyle style, float slider, QSize size)
{
    QImage image(size, QImage::Format_RGB32);
    for (int y = 0; y < size.height(); ++y)
        for (int x = 0; x < size.width(); ++x)
            image.setPixel(x, y, patchColor(style, planePoint({ x, y }, size, slider)).rgb());
    return image;
}

// Photon's thumb: an outline, a raised bevel and a sunk one round the color.
void paintThumb(QPainter& p, const QRect& r, const Palette& palette, const QColor& color)
{
    const QColor lit = shade(palette.face, palette.button);
    const QColor shaded = shade(palette.face, -palette.button);
    p.setPen(palette.outline);
    p.drawRect(r.adjusted(0, 0, -1, -1));
    const QRect raised = r.adjusted(1, 1, -1, -1);
    p.fillRect(raised, lit);
    p.fillRect(raised.adjusted(1, 1, 0, 0), shaded);
    const QRect sunk = raised.adjusted(1, 1, -1, -1);
    p.fillRect(sunk, shaded);
    p.fillRect(sunk.adjusted(1, 1, 0, 0), lit);
    p.fillRect(sunk.adjusted(1, 1, -1, -1), color);
}

void paintRing(QPainter& p, QPoint at, const QColor& color)
{
    const int radius = int(ringRows.size()) - 1;
    for (int dy = -radius; dy <= radius; ++dy) {
        const std::string_view row = ringRows[radius - std::abs(dy)];
        for (int dx = -radius; dx <= radius; ++dx) {
            const char kind = row[dx + radius];
            if (kind == '.')
                continue;
            const QColor& ink = kind == 'd' ? markDark : (kind == 'l' ? markLight : color);
            p.fillRect(at.x() + dx, at.y() + dy, 1, 1, ink);
        }
    }
}

} // namespace

QColor patchColor(PatchStyle style, const PatchPoint& point)
{
    const QColor color = style == PatchStyle::Rgb
        ? QColor::fromRgbF(point.across, point.up, point.slider)
        : QColor::fromHslF(point.across < 1 ? point.across : 0, point.slider, point.up);
    return QColor(color.rgb());
}

PatchPoint patchPoint(PatchStyle style, const QColor& color, const PatchPoint& previous)
{
    if (style == PatchStyle::Rgb)
        return { color.redF(), color.greenF(), color.blueF() };
    const float hue = color.hslHueF();
    return { hue < 0 ? previous.across : hue, color.lightnessF(), color.hslSaturationF() };
}

PatchPoint planePoint(QPoint at, QSize size, float slider)
{
    return { along(at.x(), size.width()), along(size.height() - 1 - at.y(), size.height()),
        slider };
}

QPoint planePixel(const PatchPoint& point, QSize size)
{
    return { pixelAlong(point.across, size.width()),
        size.height() - 1 - pixelAlong(point.up, size.height()) };
}

ColorPatch::ColorPatch(const Palette& palette, QWidget* parent)
    : QWidget(parent)
    , m_palette(palette)
    , m_style(new QComboBox(this))
{
    m_style->addItems({ u"RGB"_s, u"HLS"_s });
    m_style->setFixedHeight(lineHeight(controlHeight, font()));
    auto* row = new QHBoxLayout;
    row->setSpacing(labelGap);
    row->addStretch();
    row->addWidget(new QLabel(u"Patch Style:"_s, this));
    row->addWidget(m_style);
    row->addStretch();
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(margin, margin, margin, margin);
    layout->addLayout(row);
    layout->addStretch();
    connect(m_style, &QComboBox::currentIndexChanged, this, [this] {
        m_point = patchPoint(style(), m_color);
        update();
    });
}

void ColorPatch::setColor(const QColor& color)
{
    if (color != patchColor(style(), m_point))
        m_point = patchPoint(style(), color, m_point);
    m_color = color;
    update();
}

PatchStyle ColorPatch::style() const { return PatchStyle(m_style->currentIndex()); }

int ColorPatch::areaTop() const { return margin + m_style->height() + rowToArea; }

QRect ColorPatch::slider() const
{
    return { margin, areaTop() + rimInset, sliderWidth,
        height() - areaTop() - margin - 2 * rimInset };
}

QRect ColorPatch::plane() const
{
    const int left = margin + sliderWidth + sliderGap;
    return { left, areaTop(), width() - left - margin, height() - areaTop() - margin };
}

void ColorPatch::paintEvent(QPaintEvent*)
{
    QPainter p(this);
    paintSlider(p);
    paintPlane(p);
}

void ColorPatch::paintSlider(QPainter& p) const
{
    // The slider's rim, unlike the plane's, is dark at both its corners.
    const QRect rim = slider();
    p.fillRect(rim, shade(m_palette.face, -m_palette.button));
    p.fillRect(rim.adjusted(1, 1, 0, 0), shade(m_palette.face, m_palette.button));
    p.fillRect(rim.adjusted(1, 1, -1, -1), m_palette.outline);
    const QRect inside = rim.adjusted(2, 2, -2, -2);
    for (int row = 0; row < inside.height(); ++row) {
        const float part = along(inside.height() - 1 - row, inside.height());
        const QColor color = patchColor(style(), { m_point.across, m_point.up, part });
        p.fillRect(inside.left(), inside.top() + row, inside.width(), 1, color);
    }
    const int travel = rim.height() + 2 * rimInset - thumbSize.height();
    // Photon measures the thumb's place from the bottom and rounds it down.
    const int up = int(m_point.slider * float(travel));
    const QPoint thumb(rim.left(), areaTop() + travel - up);
    paintThumb(p, QRect(thumb, thumbSize), m_palette, m_color);
}

void ColorPatch::paintPlane(QPainter& p)
{
    const QRect rim = plane();
    paint::rim(p, rim, m_palette);
    p.setPen(m_palette.outline);
    p.drawRect(rim.adjusted(1, 1, -2, -2));
    const QRect inside = rim.adjusted(2, 2, -2, -2);
    if (m_plane.size() != inside.size() || m_planeStyle != style()
        || m_planeSlider != m_point.slider) {
        m_plane = planeImage(style(), m_point.slider, inside.size());
        m_planeStyle = style();
        m_planeSlider = m_point.slider;
    }
    p.drawImage(inside.topLeft(), m_plane);
    p.setClipRect(inside);
    paintRing(p, inside.topLeft() + planePixel(m_point, inside.size()), m_color);
}

void ColorPatch::mousePressEvent(QMouseEvent* event)
{
    const QPoint at = event->position().toPoint();
    if (event->button() != Qt::LeftButton)
        return;
    if (slider().adjusted(0, -rimInset, 0, rimInset).contains(at))
        m_dragged = Part::Slider;
    else if (plane().contains(at))
        m_dragged = Part::Plane;
    drag(at);
}

void ColorPatch::mouseMoveEvent(QMouseEvent* event) { drag(event->position().toPoint()); }

void ColorPatch::mouseReleaseEvent(QMouseEvent*) { m_dragged = Part::None; }

void ColorPatch::drag(QPoint at)
{
    if (m_dragged == Part::None)
        return;
    if (m_dragged == Part::Slider) {
        const QRect inside = slider().adjusted(2, 2, -2, -2);
        m_point.slider = along(inside.bottom() - at.y(), inside.height());
    } else {
        const QRect inside = plane().adjusted(2, 2, -2, -2);
        m_point = planePoint(at - inside.topLeft(), inside.size(), m_point.slider);
    }
    m_color = patchColor(style(), m_point);
    update();
    emit picked(m_color);
}
