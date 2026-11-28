#pragma once

#include <QColor>
#include <QDialog>

#include <array>

class ColorGrid;
class ColorPatch;
class QSpinBox;
class QStackedWidget;
struct Palette;

// Photon's color selector: the color's red, green and blue, its well and a dropper over two tabs,
// Palettes and Patches. It announces each color it passes through; whoever opened it puts the old
// color back if it is rejected.
class ColorSelector : public QDialog {
    Q_OBJECT

public:
    // Titled `Select <name> Color…`.
    ColorSelector(
        const QString& name, const QColor& initial, const Palette& palette, QWidget* parent);

    QColor color() const { return m_color; }

signals:
    void colorChanged(const QColor& color);

protected:
    void showEvent(QShowEvent* event) override;
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;

private:
    void setColor(const QColor& color);
    // Shows the color in the fields, the grid and the patch.
    void display();
    QRect tab(int index) const;

    const Palette& m_palette;
    QColor m_color;
    std::array<QSpinBox*, 3> m_channels;
    ColorGrid* m_grid;
    ColorPatch* m_patch;
    QStackedWidget* m_pages;
};
