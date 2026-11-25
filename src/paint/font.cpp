#include "paint/font.h"

#include <QDir>
#include <QFontDatabase>

using namespace Qt::StringLiterals;

namespace {

// A widget's font takes what it leaves unset from the desktop's, and the desktop's style name
// outranks the weight.
QFont photonFont(const QString& family)
{
    QFont font(family, -1, QFont::Normal);
    font.setStyleName(QString());
    font.setPixelSize(paint::textPixels);
    font.setStyleStrategy(QFont::NoAntialias);
    font.setHintingPreference(QFont::PreferFullHinting);
    return font;
}

} // namespace

namespace paint {

void addFonts()
{
    for (const QFileInfo& file : QDir(u":/fonts"_s).entryInfoList())
        if (QFontDatabase::addApplicationFont(file.filePath()) < 0)
            qWarning("%s: cannot load", qUtf8Printable(file.filePath()));
}

QFont textFont() { return photonFont(u"PrimaSans BT"_s); }

QFont fixedFont() { return photonFont(u"PrimaSansMono BT"_s); }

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
