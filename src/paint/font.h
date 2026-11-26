#pragma once

#include <QFont>
#include <QFontMetrics>
#include <QString>

#include <optional>

namespace paint {

// How a font is drawn: Desktop leaves it to the desktop's settings, Smooth smooths the glyphs, and
// Plain draws them unsmoothed and fully hinted, as Photon does.
enum class FontQuality { Desktop, Smooth, Plain };

// The family names of the desktop's general and fixed-pitch fonts, which stand for them.
constexpr QLatin1StringView textAlias("Text");
constexpr QLatin1StringView fixedAlias("Fixed");

// A font as the settings keep it.
struct FontChoice {
    QString family; // a family, or textAlias or fixedAlias
    QString style; // one of the family's styles, as QFontDatabase::styles() names them
    FontQuality quality = FontQuality::Plain;
    int points = 8;

    bool operator==(const FontChoice&) const = default;
};

// A font as an item keeps it: each part it leaves unset is another font's.
struct FontParts {
    std::optional<QString> family = std::nullopt;
    std::optional<QString> style = std::nullopt;
    std::optional<FontQuality> quality = std::nullopt;
    std::optional<int> points = std::nullopt;

    bool operator==(const FontParts&) const = default;
};

// `parts` over `base`: each part it leaves unset is `base`'s, and a style the family lacks is the
// family's regular face, the upright one of normal weight.
FontChoice filled(const FontParts& parts, const FontChoice& base);

// Registers PrimaSans BT and PrimaSansMono BT, which come with the program.
void addFonts();
// `family`, or the desktop's font that it stands for.
QString resolvedFamily(const QString& family);
// The font of `choice`, in pixels as Photon's points are at 96 dpi, so that a scale doubles it
// exactly.
QFont font(const FontChoice& choice);
// The shelf's text and its fixed-pitch text, Photon's TextFont08.
FontChoice textChoice();
FontChoice fixedChoice();
QFont textFont();
QFont fixedFont();

// `height`, Photon's box for a line in `photon`, taller by as much as a line in `font` is, and
// never shorter.
int boxHeight(int height, const QFont& font, const QFont& photon);

// `text` as it is, or cut to `width` and ended with three ASCII dots, as Photon's labels.
QString elided(const QString& text, const QFontMetrics& metrics, int width);

} // namespace paint
