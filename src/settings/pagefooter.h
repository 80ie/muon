#pragma once

#include <QWidget>

class QHBoxLayout;
class QPushButton;
struct Palette;

// The foot of a page in Photon: a divider over a row of buttons at the right edge.
class PageFooter : public QWidget {
public:
    PageFooter(const Palette& palette, QWidget* parent);

    // A button after the ones added before it.
    QPushButton* add(const QString& text);
    // The row the buttons are in, for what goes before them.
    QHBoxLayout* row() const { return m_row; }

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    const Palette& m_palette;
    QHBoxLayout* m_row;
};
