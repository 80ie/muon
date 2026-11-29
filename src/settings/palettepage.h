#pragma once

#include <QColor>
#include <QPointer>
#include <QString>
#include <QWidget>

#include <utility>
#include <vector>

class ColorSelector;
class ColorWell;
class PaletteEditor;
class QSlider;
class QSpinBox;
class RampStrip;
class Section;
class Sections;
struct Palette;

// The palette editor in Photon's sections: the ramp as a strip with its contrast and chroma, the
// shades, and a well for each named color. Every change shows on the panel at once.
class PalettePage : public QWidget {
    Q_OBJECT

public:
    PalettePage(PaletteEditor& editor, QWidget* parent);

private:
    using Wells = std::vector<std::pair<QString, QColor Palette::*>>;
    struct NamedWell {
        QColor Palette::* member;
        ColorWell* well;
    };
    struct AmountSlider {
        double Palette::* member;
        QSlider* slider;
    };
    struct ShadeBox {
        int Palette::* member;
        QSpinBox* box;
    };

    Sections* ramp();
    Sections* colors();
    Section* face();
    Section* shades();
    Section* wells(const QString& title, const Wells& named);
    void refresh();
    // The color selector on `tone`, one at a time; it shows each color on the panel as it passes
    // through, and Cancel puts back only what it changed.
    void chooseTone(int tone);
    void resetTone(int tone);

    PaletteEditor& m_editor;
    RampStrip* m_strip;
    QSpinBox* m_dim = nullptr;
    std::vector<AmountSlider> m_amounts;
    std::vector<ShadeBox> m_shades;
    std::vector<NamedWell> m_named;
    QPointer<ColorSelector> m_selector;
};
