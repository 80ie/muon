#pragma once

#include <QWidget>

struct Palette;

// Photon's dropper: a flat button that, once clicked, takes the color of the next pixel clicked
// anywhere on the screen. Escape gives up.
class Dropper : public QWidget {
    Q_OBJECT

public:
    Dropper(const Palette& palette, QWidget* parent = nullptr);

signals:
    void picked(const QColor& color);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;

private:
    void stop();

    const Palette& m_palette;
    bool m_picking = false;
};
