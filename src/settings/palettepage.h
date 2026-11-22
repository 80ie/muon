#pragma once

#include <QColor>
#include <QWidget>

#include <functional>
#include <optional>
#include <vector>

class PaletteEditor;
class QGridLayout;
class QLabel;
class QPushButton;
class QSlider;
class RampStrip;
struct Palette;

// The palette editor of spec 8.2: the ramp as a strip, its contrast and chroma, the named colors.
// Every change shows on the panel at once.
class PalettePage : public QWidget {
    Q_OBJECT

public:
    PalettePage(PaletteEditor& editor, QWidget* parent);

private:
    using Change = std::function<Palette(Palette, const QColor&)>;
    struct NamedButton {
        QColor Palette::* member;
        QPushButton* button;
    };
    struct AmountSlider {
        double Palette::* member;
        QSlider* slider;
        QLabel* value;
    };

    void addSlider(QGridLayout& grid, const QString& label, double Palette::* member);
    void refresh();
    // A color dialog on `initial` that shows each color it passes through on the panel, made into
    // a palette by `change`, and puts the palette back if it is cancelled.
    void pick(const QString& title, const QColor& initial, const Change& change);
    void chooseTone(int tone);
    void resetTone(int tone);

    PaletteEditor& m_editor;
    RampStrip* m_strip;
    QPushButton* m_reset;
    std::vector<AmountSlider> m_amounts;
    std::vector<NamedButton> m_named;
    std::optional<int> m_current;
};
