#include "settings/placement.h"
#include "paint/side.h"

#include <QImage>
#include <QMouseEvent>
#include <QPainter>

#include <array>

namespace {

// Photon's 91 px square: three columns and rows of cells, an outline between and round them.
constexpr int starts[] { 1, 14, 78 };
constexpr int extents[] { 12, 63, 12 };
constexpr int side = 91;

constexpr QRect cell(int column, int row)
{
    return { starts[column], starts[row], extents[column], extents[row] };
}

struct Bar {
    Qt::Edge edge;
    QRect cell;
};

constexpr std::array bars { Bar { Qt::LeftEdge, cell(0, 1) }, Bar { Qt::RightEdge, cell(2, 1) },
    Bar { Qt::TopEdge, cell(1, 0) }, Bar { Qt::BottomEdge, cell(1, 2) } };
constexpr std::array corners { cell(0, 0), cell(2, 0), cell(0, 2), cell(2, 2) };
constexpr QRect desktopCell = cell(1, 1);
constexpr QRect windowFrame(28, 26, 39, 24);

// Photon's greys as offsets from its face, d8, measured on the rasters (photon-look.md).
constexpr int light = 8;
constexpr int plate = -12;
constexpr int dark = -53;
constexpr int low = -47;
constexpr int groove = -70;
constexpr int grooveEnd = -85;
constexpr int unlit = -46;
constexpr int sunkTop = -94;
constexpr int sunkSide = -80;
// The desktop's diagonals, its first row and column, its second, and its last.
constexpr std::array<int, 4> hatch { -56, -46, -48, -59 };
constexpr std::array<int, 4> deskFirst { -89, -95, -94, -97 };
constexpr std::array<int, 4> deskSecond { -61, -46, -56, -61 };
constexpr std::array<int, 4> deskLast { -81, -65, -69, -76 };

void corner(QPainter& p, const QRect& r, const Palette& palette)
{
    p.fillRect(r, shade(palette.face, plate));
    p.fillRect(r.left() + 1, r.bottom(), r.width() - 1, 1, shade(palette.face, dark));
    p.fillRect(r.right(), r.top(), 1, r.height(), shade(palette.face, dark));
    p.fillRect(r.left(), r.top(), r.width() - 1, 1, shade(palette.face, light));
    p.fillRect(r.left(), r.top(), 1, r.height(), shade(palette.face, light));
}

void unlitBar(QPainter& p, const QRect& r, const QColor& fill, const QColor& edge)
{
    p.fillRect(r, fill);
    p.fillRect(r.left(), r.top(), r.width(), 1, edge);
    p.fillRect(r.left(), r.top(), 1, r.height(), edge);
}

// Photon's ghosting: every other pixel shows the face.
void ghost(QPainter& p, const QRect& r, const Palette& palette)
{
    QImage tile(2, 2, QImage::Format_ARGB32_Premultiplied);
    tile.fill(Qt::transparent);
    tile.setPixelColor(0, 0, palette.face);
    tile.setPixelColor(1, 1, palette.face);
    p.fillRect(r, QBrush(tile));
}

// A bar with a raised face and a groove on its inner side. A top or bottom bar is the left or
// right one transposed, but for the bottom's darker outer row.
void litBar(QPainter& p, const QRect& r, Qt::Edge edge, const Palette& palette)
{
    const bool row = isHorizontal(edge);
    const bool grooveRight = edge == Qt::LeftEdge || edge == Qt::TopEdge;
    const bool bottom = edge == Qt::BottomEdge;
    const QRect column = row ? transposed(r) : r;
    const auto put = [&](int x, int y, int width, int height, int offset) {
        const QRect part(column.x() + x, column.y() + y, width, height);
        p.fillRect(row ? transposed(part) : part, shade(palette.face, offset));
    };
    const int g = grooveRight ? 9 : 1;
    const int last = column.height() - 1;
    put(0, 0, column.width(), column.height(), plate);
    put(0, 0, 11, 1, light);
    put(g, 0, 1, 1, plate);
    put(0, 0, 1, last, light);
    put(11, 1, 1, last - 1, grooveRight ? dark : bottom ? groove : low);
    put(g, 1, 1, last - 1, groove);
    put(g + 1, 1, 1, last - 1, light);
    put(1, last, 10, 1, low);
    put(g, last, 1, 1, grooveEnd);
    put(g + 1, last, 1, 1, plate);
    put(0, last, 1, 1, plate);
    put(11, last, 1, 1, grooveRight ? groove : bottom ? grooveEnd : low);
}

// A 4x4 tile whose greys run along the diagonals of x + y.
QBrush diagonals(const Palette& palette, const std::array<int, 4>& offsets)
{
    QImage tile(4, 4, QImage::Format_RGB32);
    for (int y = 0; y < 4; ++y)
        for (int x = 0; x < 4; ++x)
            tile.setPixelColor(x, y, shade(palette.face, offsets[(x + y) & 3]));
    return QBrush(tile);
}

void desktop(QPainter& p, const QRect& r, const Palette& palette)
{
    p.fillRect(r, diagonals(palette, hatch));
    p.fillRect(r.left(), r.bottom(), r.width(), 1, diagonals(palette, deskLast));
    p.fillRect(r.right(), r.top(), 1, r.height(), diagonals(palette, deskLast));
    p.fillRect(r.left(), r.top(), r.width(), 1, diagonals(palette, deskFirst));
    p.fillRect(r.left(), r.top(), 1, r.height(), diagonals(palette, deskFirst));
    p.fillRect(r.left() + 1, r.top() + 1, r.width() - 2, 1, diagonals(palette, deskSecond));
    p.fillRect(r.left() + 1, r.top() + 2, 1, r.height() - 3, diagonals(palette, deskSecond));
}

// The window on the desktop: an outline, a titlebar and a body.
void miniature(QPainter& p, const Palette& palette)
{
    const QRect inside = windowFrame.adjusted(1, 1, -1, -1);
    p.fillRect(windowFrame, palette.outline);
    p.fillRect(inside, palette.field);
    p.fillRect(inside.x(), inside.y(), inside.width(), 2, palette.chrome);
}

void paintBar(QPainter& p, const Bar& bar, bool lit, bool taken, const Palette& palette)
{
    if (lit) {
        litBar(p, bar.cell, bar.edge, palette);
        return;
    }
    unlitBar(p, bar.cell, shade(palette.face, unlit),
        shade(palette.face, isHorizontal(bar.edge) ? sunkTop : sunkSide));
    if (taken)
        ghost(p, bar.cell, palette);
}

} // namespace

Placement::Placement(QWidget* parent)
    : QWidget(parent)
{
    setFixedSize(side, side);
}

void Placement::setColors(const Palette& palette)
{
    m_palette = palette;
    update();
}

void Placement::setEdge(Qt::Edge edge)
{
    if (edge == m_edge)
        return;
    m_edge = edge;
    update();
}

void Placement::setTaken(const QList<Qt::Edge>& edges)
{
    if (edges == m_taken)
        return;
    m_taken = edges;
    update();
}

std::optional<Qt::Edge> Placement::edgeAt(QPoint pos)
{
    for (const Bar& bar : bars)
        if (bar.cell.adjusted(-1, -1, 1, 1).contains(pos))
            return bar.edge;
    return std::nullopt;
}

void Placement::paintEvent(QPaintEvent*)
{
    QPainter p(this);
    p.fillRect(rect(), m_palette.ink);
    for (const QRect& r : corners)
        corner(p, r, m_palette);
    desktop(p, desktopCell, m_palette);
    miniature(p, m_palette);
    for (const Bar& bar : bars)
        paintBar(p, bar, bar.edge == m_edge, m_taken.contains(bar.edge), m_palette);
}

void Placement::mousePressEvent(QMouseEvent* event)
{
    const auto edge = edgeAt(event->position().toPoint());
    if (event->button() != Qt::LeftButton || !edge || m_taken.contains(*edge) || *edge == m_edge)
        return;
    m_edge = *edge;
    update();
    emit chosen(*edge);
}
