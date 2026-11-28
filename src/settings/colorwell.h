#pragma once

#include <QColor>
#include <QPointer>
#include <QString>
#include <QWidget>

class ColorSelector;
struct Palette;

// Photon's color well with its label beside it. A click on the well, with either button, opens
// the color selector on its color.
class ColorWell : public QWidget {
    Q_OBJECT

public:
    ColorWell(const QString& label, const Palette& palette, QWidget* parent = nullptr);

    QColor color() const { return m_color; }
    // Shows `color` without announcing it.
    void setColor(const QColor& color);
    QSize sizeHint() const override;

signals:
    // Each color the selector passes through, and the one it opened on if it is cancelled.
    void colorChanged(const QColor& color);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;

private:
    void change(const QColor& color);

    QString m_label;
    const Palette& m_palette;
    QColor m_color;
    QPointer<ColorSelector> m_selector;
};
