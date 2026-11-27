#pragma once

#include <QColor>
#include <QString>
#include <QWidget>

#include <vector>

struct Palette;

// The colors of a Photon .pal file: 256 entries of blue, green, red and a spare byte. A missing or
// short file gives none.
std::vector<QColor> readPal(const QString& path);

// Photon's palette (PtColorPalette): picker.pal's colors in a grid of 16 by 16, the cell of the
// current color marked.
class ColorGrid : public QWidget {
    Q_OBJECT

public:
    ColorGrid(const Palette& palette, QWidget* parent = nullptr);

    void setColor(const QColor& color);

signals:
    // The user clicked the cell of `color`.
    void picked(const QColor& color);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;

private:
    // Inside the grid's outline.
    QRect cells() const;
    // The color of cell `index`, without the line after it.
    QRect cell(int index) const;
    void paintMark(QPainter& p, const QRect& r, const QColor& color) const;

    const Palette& m_palette;
    std::vector<QColor> m_colors;
    std::ptrdiff_t m_marked = -1;
};
