#include "paint/font.h"

#include <QDir>
#include <QFontDatabase>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace paint {

void addFonts()
{
    for (const QFileInfo& file : QDir(u":/fonts"_s).entryInfoList())
        if (QFontDatabase::addApplicationFont(file.filePath()) < 0)
            qWarning("%s: cannot load", qUtf8Printable(file.filePath()));
}

QString resolvedFamily(const QString& family)
{
    if (family == textAlias)
        return QFontDatabase::systemFont(QFontDatabase::GeneralFont).family();
    if (family == fixedAlias)
        return QFontDatabase::systemFont(QFontDatabase::FixedFont).family();
    return family;
}

FontChoice filled(const FontParts& parts, const FontChoice& base)
{
    FontChoice choice { parts.family.value_or(base.family), parts.style.value_or(base.style),
        parts.quality.value_or(base.quality), parts.points.value_or(base.points) };
    const QString family = resolvedFamily(choice.family);
    const QStringList styles = QFontDatabase::styles(family);
    if (styles.isEmpty() || styles.contains(choice.style))
        return choice;
    // QFontDatabase::italic() is false for an oblique face.
    const auto regular = std::ranges::find_if(styles, [&family](const QString& style) {
        const QFont face = QFontDatabase::font(family, style, -1);
        return face.weight() == QFont::Normal && face.style() == QFont::StyleNormal;
    });
    choice.style = regular == styles.end() ? styles.front() : *regular;
    return choice;
}

QFont font(const FontChoice& choice)
{
    const QString family = resolvedFamily(choice.family);
    QFont result(family, -1, QFont::Normal);
    // Qt matches the fonts the program adds by weight and slant, not by style name, which would
    // also outrank setBold(). A widget's font would take the desktop's style name if left unset.
    result.setStyleName(QString());
    const QFont face = QFontDatabase::font(family, choice.style, -1);
    result.setWeight(face.weight());
    result.setStyle(face.style());
    result.setPixelSize(qRound(choice.points * 96.0 / 72));
    // Photon does not kern: the "Tu" of its clock keeps a column between.
    result.setKerning(false);
    switch (choice.quality) {
    case FontQuality::Desktop:
        break;
    case FontQuality::Smooth:
        result.setStyleStrategy(QFont::PreferAntialias);
        break;
    case FontQuality::Plain:
        result.setStyleStrategy(QFont::NoAntialias);
        result.setHintingPreference(QFont::PreferFullHinting);
        break;
    }
    return result;
}

FontChoice textChoice() { return { u"PrimaSans BT"_s, u"Roman"_s, FontQuality::Plain, 8 }; }

FontChoice fixedChoice() { return { u"PrimaSansMono BT"_s, u"Roman"_s, FontQuality::Plain, 8 }; }

QFont textFont() { return font(textChoice()); }

QFont fixedFont() { return font(fixedChoice()); }

int boxHeight(int height, const QFont& font, const QFont& photon)
{
    return height + std::max(0, QFontMetrics(font).height() - QFontMetrics(photon).height());
}

QString elided(const QString& text, const QFontMetrics& metrics, int width)
{
    if (metrics.horizontalAdvance(text) <= width)
        return text;
    const QString dots = u"..."_s;
    // The longest prefix that fits with the dots, found between one that does and one that does
    // not.
    qsizetype fits = 0;
    qsizetype over = text.size();
    while (over - fits > 1) {
        const qsizetype middle = (fits + over) / 2;
        (metrics.horizontalAdvance(text.left(middle) + dots) <= width ? fits : over) = middle;
    }
    if (fits > 0 && text[fits - 1].isHighSurrogate())
        --fits;
    return text.left(fits) + dots;
}

} // namespace paint
