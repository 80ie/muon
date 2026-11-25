#include "paint/font.h"

#include <QDir>
#include <QFontDatabase>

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

QFont font(const FontChoice& choice)
{
    QFont result(resolvedFamily(choice.family), -1, QFont::Normal);
    // A widget's font takes what it leaves unset from the desktop's, and the desktop's style name
    // outranks the weight: an empty style is set too.
    result.setStyleName(choice.style);
    result.setPixelSize(qRound(choice.points * 96.0 / 72));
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
