#pragma once

#include <QColor>
#include <QString>

#include <map>
#include <optional>

constexpr int darkestTone = -6;
constexpr int lightestTone = 5;
constexpr int darkestChrome = -2;
constexpr int lightestChrome = 1;

// How far the OKLab lightness of `tone` lies from the face's at contrast 1.
double lightnessOffset(int tone);

struct Palette {
    QColor face { 0xa2, 0x94, 0x8a };
    double contrast = 1;
    double chroma = 1;
    // The tones a button's face runs from at its top to its bottom.
    int buttonTop = 1;
    int buttonBottom = 1;
    QColor ink { 0x02, 0x02, 0x00 };
    QColor fill { 0x58, 0x4a, 0x0c };
    QColor selection { 0x7a, 0x11, 0x0f };
    QColor pagerDesk { 0x5c, 0x30, 0x0e };
    QColor chrome { 0x78, 0x34, 0x0a };
    // How far dim ink lies from the ink toward the face, from 0 to 1.
    double dim = 0.5;
    std::map<int, QColor> overrides;

    // Tones run from darkestTone to lightestTone, the face at 0.
    QColor tone(int number) const;
    QColor chromeTone(int number) const;
    QColor dimInk() const;
    // Whichever of the ink and the ramp's two ends lies farthest from the selection in lightness.
    QColor selectionInk() const;

    bool operator==(const Palette&) const = default;
};

std::optional<Palette> loadPalette(const QString& path);
bool savePalette(const Palette& palette, const QString& path);
