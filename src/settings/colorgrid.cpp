#include "settings/colorgrid.h"
#include "paint/bevel.h"
#include "palette/palette.h"

#include <QFile>
#include <QMouseEvent>
#include <QPainter>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace {

constexpr int palEntries = 256;
constexpr int palBytes = palEntries * 4;
constexpr int side = 16;
constexpr int margin = 3;
constexpr QLatin1StringView pickerPal = ":/photon/picker.pal"_L1;

// Within a cell's lit top row and left column, a row and a column halfway back to its color, less
// one, as Photon draws them.
QColor halfway(const QColor& lit, const QColor& color)
{
    const auto channel = [](int a, int b) { return std::max((a + b) / 2 - 1, 0); };
    return { channel(lit.red(), color.red()), channel(lit.green(), color.green()),
        channel(lit.blue(), color.blue()) };
}

} // namespace

std::vector<QColor> readPal(const QString& path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        qWarning("%s: %s", qUtf8Printable(path), qUtf8Printable(file.errorString()));
        return { };
    }
    const QByteArray bytes = file.read(palBytes);
    if (bytes.size() < palBytes) {
        qWarning("%s: shorter than a palette", qUtf8Printable(path));
        return { };
    }
    std::vector<QColor> colors;
    for (int i = 0; i < palBytes; i += 4)
        colors.emplace_back(quint8(bytes[i + 2]), quint8(bytes[i + 1]), quint8(bytes[i]));
    return colors;
}

ColorGrid::ColorGrid(const Palette& palette, QWidget* parent)
    : QWidget(parent)
    , m_palette(palette)
    , m_colors(readPal(pickerPal))
{
}

void ColorGrid::setColor(const QColor& color)
{
    const auto found = std::ranges::find(m_colors, color);
    m_marked = found == m_colors.end() ? -1 : found - m_colors.begin();
    update();
}

QRect ColorGrid::cells() const
{
    return rect().adjusted(margin + 2, margin + 2, -margin - 2, -margin - 2);
}

QRect ColorGrid::cell(int index) const
{
    const QRect all = cells();
    const auto edge
        = [](int start, int size, int line) { return start + line * (size + 1) / side; };
    const int column = index % side;
    const int row = index / side;
    const QPoint from(edge(all.left(), all.width(), column), edge(all.top(), all.height(), row));
    const QPoint to(
        edge(all.left(), all.width(), column + 1) - 2, edge(all.top(), all.height(), row + 1) - 2);
    return { from, to };
}

void ColorGrid::paintEvent(QPaintEvent*)
{
    QPainter p(this);
    paint::etchedBox(p, rect().adjusted(margin, margin, -margin, -margin), m_palette);
    p.fillRect(cells(), cellLine);
    for (std::size_t i = 0; i < m_colors.size(); ++i) {
        const QRect r = cell(int(i));
        const QColor lit = shade(m_colors[i], m_palette.button);
        p.fillRect(r, lit);
        p.fillRect(r.adjusted(1, 1, 0, 0), halfway(lit, m_colors[i]));
        p.fillRect(r.adjusted(2, 2, 0, 0), m_colors[i]);
    }
    if (m_marked >= 0) {
        p.setClipRect(cells());
        paintMark(p, cell(int(m_marked)), m_colors[std::size_t(m_marked)]);
    }
}

// Photon's mark lifts the cell by 2 px over the lines after it: a dark edge and a black one at its
// right and bottom, and a shadow beyond them.
void ColorGrid::paintMark(QPainter& p, const QRect& r, const QColor& color) const
{
    const QRect mark = r.adjusted(0, 0, 2, 2);
    const QColor dark = shade(color, -m_palette.button);
    p.fillRect(mark, markDark);
    p.fillRect(mark.adjusted(0, 0, -1, -1), dark);
    p.fillRect(mark.adjusted(0, 0, -2, -2), halfway(dark, color));
    p.fillRect(mark.adjusted(0, 0, -3, -3), halfway(shade(color, m_palette.button), color));
    p.fillRect(mark.adjusted(1, 1, -3, -3), color);
    p.fillRect(mark.right() + 1, mark.top(), 2, mark.height(), markShadow);
    p.fillRect(mark.left(), mark.bottom() + 1, mark.width() + 2, 1, markShadow);
    p.fillRect(mark.left(), mark.bottom() + 2, mark.width() + 1, 1, markShadow);
}

void ColorGrid::mousePressEvent(QMouseEvent* event)
{
    const QRect all = cells();
    const QPoint at = event->position().toPoint();
    if (!all.contains(at) || m_colors.empty())
        return;
    const int column = (at.x() - all.left()) * side / (all.width() + 1);
    const int row = (at.y() - all.top()) * side / (all.height() + 1);
    emit picked(m_colors[std::size_t(row * side + column)]);
}
