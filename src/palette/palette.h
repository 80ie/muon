#pragma once

#include <QColor>
#include <QString>

#include <map>
#include <optional>

constexpr int darkestTone = -6;
constexpr int lightestTone = 5;
constexpr int darkestChrome = -2;
constexpr int lightestChrome = 1;
// A shade moves every channel by at most this much.
constexpr int mostShade = 255;

// How far the OKLab lightness of `tone` lies from the face's at contrast 1.
double lightnessOffset(int tone);

struct Palette {
    // Each part has a base of its own, shaded by `edge`, `button` and `bevel`.
    // The face is items, buttons and the shelf, and tone 0 of the ramp.
    QColor face { 0xd8, 0xd8, 0xd8 };
    double contrast = 1;
    double chroma = 1;
    // Separators and World View's pane.
    QColor sunk { 0xc0, 0xc0, 0xc0 };
    // Every box's outline.
    QColor outline { 0x4b, 0x4b, 0x4b };
    // Text.
    QColor ink { 0x00, 0x00, 0x00 };
    // The header's + and −, and a minimized task's mark.
    QColor glyph { 0x60, 0x60, 0x60 };
    // Text fields.
    QColor field { 0xf4, 0xf4, 0xf4 };
    // The focused task's fill.
    QColor active { 0xf9, 0xf4, 0xe4 };
    // Balloon help.
    QColor balloon { 0xfe, 0xff, 0xb1 };
    // World View's desks.
    QColor desk { 0xc4, 0xc5, 0xb0 };
    // World View's current desk.
    QColor currentDesk { 0xe4, 0xe0, 0xda };
    // World View's focused window rim.
    QColor window { 0x8c, 0x8c, 0xff };
    // World View's grid lines.
    QColor lattice { 0xff, 0xff, 0xff };
    QColor fill { 0x58, 0x4a, 0x0c };
    QColor selection { 0x7a, 0x11, 0x0f };
    // The window manager's active titlebar.
    QColor chrome { 0x5c, 0x8b, 0xdf };
    // The active titlebar's text.
    QColor title { 0xff, 0xff, 0xff };
    // How far an item's box and the shelf's ridge lie from their base, in each channel.
    int edge = 50;
    // A button's face runs from face+button to face-button.
    int button = 20;
    // A button's bevel lies this far from its face.
    int bevel = 40;
    // How far dim ink lies from the ink toward the face, from 0 to 1.
    double dim = 0.5;
    std::map<int, QColor> overrides;

    // Tones run from darkestTone to lightestTone, the face at 0.
    QColor tone(int number) const;
    QColor chromeTone(int number) const;
    // Sets the greys from the face, as `greys` says.
    void followFace();
    QColor dimInk() const;
    // Whichever of the ink and the ramp's two ends lies farthest from the selection in lightness.
    QColor selectionInk() const;

    bool operator==(const Palette&) const = default;
};

// A grey follows the face: its lightness lies `offset` from the face's at contrast 1, in the
// face's hue and chroma. Measured off Photon's defaults against its face d8d8d8.
struct Grey {
    QColor Palette::* color;
    double offset;
};
inline constexpr Grey greys[] {
    { &Palette::sunk, -0.074 },
    { &Palette::outline, -0.469 },
    { &Palette::glyph, -0.393 },
    { &Palette::field, 0.085 },
    { &Palette::lattice, 0.118 },
    { &Palette::desk, -0.065 },
    { &Palette::currentDesk, 0.026 },
};

// `base` with `amount` added to each channel, kept within 0 to 255, as Photon shades: not by
// mixing in white or black. Negative darkens.
QColor shade(const QColor& base, int amount);

// Photon's etch, the same on any palette: black over the top and left, white under the bottom
// and right.
const QColor etchDark { 0, 0, 0, 20 };
const QColor etchLight { 255, 255, 255, 40 };

// The two lines under a title strip, the same on any palette: black at a quarter, then white at
// half.
const QColor stripDark { 0, 0, 0, 64 };
const QColor stripLight { 255, 255, 255, 128 };

// Photon's slider, the same on any palette: a groove's three shades from its top and its light
// lower edge, a tick's three greys, and the thumb's shadow. Halves are 127, as Qt rounds a blend
// up where Photon's rounds down.
const QColor grooveShades[] { { 0xc0, 0xc0, 0xc0, 127 }, { 0x80, 0x80, 0x80, 127 },
    { 0x40, 0x40, 0x40, 127 } };
const QColor grooveLight { 255, 255, 255, 127 };
const QColor tickLight { 255, 255, 255, 127 };
const QColor tickMiddle { 0x88, 0x88, 0x88, 127 };
const QColor tickDark { 0, 0, 0, 127 };
const QColor thumbShadow { 0, 0, 0, 64 };
// A thumb's base lies this far above the face, as Photon's slider color (dc) does.
constexpr int thumbLift = 4;

// Photon's color selector, the same on any palette: the lines between the palette's cells, the
// black and white of a mark on a color, and the shadow of the marked cell.
const QColor cellLine { 0x33, 0x33, 0x33 };
const QColor markDark { 0, 0, 0 };
const QColor markLight { 255, 255, 255 };
const QColor markShadow { 0, 0, 0, 64 };

std::optional<Palette> loadPalette(const QString& path);
bool savePalette(const Palette& palette, const QString& path);
