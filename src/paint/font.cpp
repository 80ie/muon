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

} // namespace paint
