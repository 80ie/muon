#pragma once

#include <QColor>
#include <QWidget>

#include <functional>
#include <optional>
#include <vector>

class ColorWell;
class PaletteEditor;
class QComboBox;
class QFormLayout;
class QGroupBox;
class QLabel;
class QPushButton;
class QSlider;
class QSpinBox;
class RampStrip;
struct Palette;

// The palette editor: the ramp as a strip, its contrast and chroma, the button face's
// tones, the named colors, the bases and their shades. Every change shows on the panel at once.
class PalettePage : public QWidget {
    Q_OBJECT

public:
    PalettePage(PaletteEditor& editor, QWidget* parent);

private:
    using Change = std::function<Palette(Palette, const QColor&)>;
    struct NamedWell {
        QColor Palette::* member;
        ColorWell* well;
    };
    struct DerivedSwatch {
        QColor (Palette::*color)() const;
        QLabel* label;
    };
    struct AmountSlider {
        double Palette::* member;
        QSlider* slider;
        QLabel* value;
    };
    struct ToneBox {
        int Palette::* member;
        QComboBox* box;
    };
    struct ShadeBox {
        int Palette::* member;
        QSpinBox* box;
    };

    void addNamed(QFormLayout& form, const QString& label, QColor Palette::* member);
    // A swatch of a color the palette mixes rather than stores.
    QLabel* derivedSwatch(QColor (Palette::*color)() const);
    // A slider over `member` from 0 to `most`, and a label for its value, both unplaced.
    AmountSlider addAmount(double Palette::* member, int most);
    QGroupBox* buttonTones();
    QGroupBox* bases();
    QGroupBox* shades();
    void refresh();
    // The color selector on `initial`, for the color `name`: it shows each color it passes through
    // on the panel, made into a palette by `change`, and puts the palette back if it is cancelled.
    void pick(const QString& name, const QColor& initial, const Change& change);
    void chooseTone(int tone);
    void resetTone(int tone);

    PaletteEditor& m_editor;
    RampStrip* m_strip;
    QPushButton* m_reset;
    std::vector<AmountSlider> m_amounts;
    std::vector<ToneBox> m_tones;
    std::vector<ShadeBox> m_shades;
    std::vector<NamedWell> m_named;
    std::vector<DerivedSwatch> m_derived;
    std::optional<int> m_current;
};
