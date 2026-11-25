#include "palette/palette.h"
#include "palette/oklab.h"

#include <QFileInfo>
#include <QSettings>

#include <algorithm>
#include <array>
#include <cmath>
#include <utility>

using namespace Qt::StringLiterals;

namespace {

// OKLab lightness of each tone, darkest first, relative to the face at contrast 1.
constexpr std::array lightnessOffsets { -0.376, -0.276, -0.176, -0.106, -0.066, -0.031, 0.0, 0.034,
    0.094, 0.144, 0.200, 0.234 };
static_assert(lightnessOffsets.size() == lightestTone - darkestTone + 1);

struct ChromeStep {
    double lightness;
    double chroma;
};
// Each chrome tone's OKLab lightness offset and chroma factor against the chrome, darkest first,
// measured off the window decor colors roles.j2 made from the stock scheme.
constexpr std::array<ChromeStep, 4> chromeSteps { { { -0.180, 0.48 }, { -0.118, 0.67 }, { 0, 1 },
    { 0.266, 1.46 } } };
static_assert(chromeSteps.size() == lightestChrome - darkestChrome + 1);

// Chroma tapers linearly to zero at black and at white, as mixing in black or white does.
double chromaScale(double lightness, double faceLightness)
{
    if (lightness < faceLightness)
        return lightness / faceLightness;
    if (lightness > faceLightness)
        return (1 - lightness) / (1 - faceLightness);
    return 1;
}

constexpr std::pair<QLatin1StringView, QColor Palette::*> colorKeys[] {
    { "palette/face"_L1, &Palette::face },
    { "palette/ink"_L1, &Palette::ink },
    { "palette/fill"_L1, &Palette::fill },
    { "palette/selection"_L1, &Palette::selection },
    { "palette/chrome"_L1, &Palette::chrome },
};

// Missing from older files, which keep the defaults.
constexpr std::pair<QLatin1StringView, QColor Palette::*> baseKeys[] {
    { "palette/sunk"_L1, &Palette::sunk },
    { "palette/outline"_L1, &Palette::outline },
    { "palette/glyph"_L1, &Palette::glyph },
    { "palette/field"_L1, &Palette::field },
    { "palette/active"_L1, &Palette::active },
    { "palette/balloon"_L1, &Palette::balloon },
    { "palette/desk"_L1, &Palette::desk },
    { "palette/current_desk"_L1, &Palette::currentDesk },
    { "palette/window"_L1, &Palette::window },
    { "palette/lattice"_L1, &Palette::lattice },
};

constexpr std::pair<QLatin1StringView, int Palette::*> shadeKeys[] {
    { "palette/edge"_L1, &Palette::edge },
    { "palette/button"_L1, &Palette::button },
    { "palette/bevel"_L1, &Palette::bevel },
};

// Leaves `color` alone when the file has no `key`.
bool readColor(const QSettings& ini, QLatin1StringView key, QColor& color)
{
    const QVariant value = ini.value(key);
    if (!value.isValid())
        return true;
    color = QColor::fromString(value.toString());
    return color.isValid();
}

constexpr std::pair<QLatin1StringView, int Palette::*> toneKeys[] {
    { "palette/button_top"_L1, &Palette::buttonTop },
    { "palette/button_bottom"_L1, &Palette::buttonBottom },
};

} // namespace

double lightnessOffset(int tone) { return lightnessOffsets[tone - darkestTone]; }

QColor shade(const QColor& base, int amount)
{
    const auto channel = [amount](int value) { return std::clamp(value + amount, 0, 255); };
    return QColor(channel(base.red()), channel(base.green()), channel(base.blue()));
}

QColor Palette::tone(int number) const
{
    if (const auto it = overrides.find(number); it != overrides.end())
        return it->second;
    const Oklab base = toOklab(face);
    const double offset = contrast * lightnessOffset(number);
    const double lightness = std::clamp(base.lightness + offset, 0.0, 1.0);
    const double scale = chroma * chromaScale(lightness, base.lightness);
    return fromOklab({ lightness, base.a * scale, base.b * scale });
}

QColor Palette::chromeTone(int number) const
{
    if (number == 0)
        return chrome;
    const Oklab base = toOklab(chrome);
    const ChromeStep step = chromeSteps[number - darkestChrome];
    return fromOklab({ std::clamp(base.lightness + step.lightness, 0.0, 1.0), base.a * step.chroma,
        base.b * step.chroma });
}

QColor Palette::dimInk() const { return mix(ink, tone(0), dim); }

QColor Palette::selectionInk() const
{
    const double behind = toOklab(selection).lightness;
    const auto distance
        = [behind](const QColor& color) { return std::abs(toOklab(color).lightness - behind); };
    return std::ranges::max({ ink, tone(darkestTone), tone(lightestTone) }, { }, distance);
}

std::optional<Palette> loadPalette(const QString& path)
{
    if (!QFileInfo(path).isReadable()) {
        qWarning("%s: cannot read", qUtf8Printable(path));
        return std::nullopt;
    }
    const auto bad = [&path](QAnyStringView key) {
        qWarning("%s: bad or missing %s", qUtf8Printable(path), qUtf8Printable(key.toString()));
        return std::nullopt;
    };

    QSettings ini(path, QSettings::IniFormat);
    Palette palette;
    for (const auto& [key, member] : colorKeys) {
        palette.*member = QColor::fromString(ini.value(key).toString());
        if (!(palette.*member).isValid())
            return bad(key);
    }
    // Older files keep the desk under pager_desk.
    if (!readColor(ini, "palette/pager_desk"_L1, palette.desk))
        return bad(u"palette/pager_desk");
    for (const auto& [key, member] : baseKeys)
        if (!readColor(ini, key, palette.*member))
            return bad(key);
    bool ok = false;
    palette.contrast = ini.value("palette/contrast").toDouble(&ok);
    if (!ok)
        return bad(u"palette/contrast");
    // Missing from older files, presets and history among them.
    palette.chroma = ini.value("palette/chroma", 1).toDouble(&ok);
    if (!ok)
        return bad(u"palette/chroma");
    palette.dim = ini.value("palette/dim", Palette().dim).toDouble(&ok);
    if (!ok || palette.dim < 0 || palette.dim > 1)
        return bad(u"palette/dim");
    for (const auto& [key, member] : toneKeys) {
        palette.*member = ini.value(key, 1).toInt(&ok);
        if (!ok || palette.*member < darkestTone || palette.*member > lightestTone)
            return bad(key);
    }

    for (const auto& [key, member] : shadeKeys) {
        palette.*member = ini.value(key, palette.*member).toInt(&ok);
        if (!ok || palette.*member < 0 || palette.*member > mostShade)
            return bad(key);
    }

    ini.beginGroup("override");
    for (const QString& key : ini.childKeys()) {
        const int number = key.mid(4).toInt(&ok);
        const QColor color = QColor::fromString(ini.value(key).toString());
        if (!key.startsWith("tone"_L1) || !ok || number < darkestTone || number > lightestTone
            || !color.isValid())
            return bad(u"override/"_s + key);
        palette.overrides[number] = color;
    }
    return palette;
}

bool savePalette(const Palette& palette, const QString& path)
{
    QSettings ini(path, QSettings::IniFormat);
    ini.clear();
    for (const auto& [key, member] : colorKeys)
        ini.setValue(key, (palette.*member).name());
    for (const auto& [key, member] : baseKeys)
        ini.setValue(key, (palette.*member).name());
    ini.setValue("palette/contrast", palette.contrast);
    ini.setValue("palette/chroma", palette.chroma);
    ini.setValue("palette/dim", palette.dim);
    for (const auto& [key, member] : toneKeys)
        ini.setValue(key, palette.*member);
    for (const auto& [key, member] : shadeKeys)
        ini.setValue(key, palette.*member);
    for (const auto& [number, color] : palette.overrides)
        ini.setValue(u"override/tone"_s + QString::number(number), color.name());
    ini.sync();
    if (ini.status() == QSettings::NoError)
        return true;
    qWarning("%s: cannot write", qUtf8Printable(path));
    return false;
}
