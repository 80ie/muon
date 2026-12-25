#include "widgets/clockformat.h"

#include <QDateTime>

#include <locale.h>
#include <time.h>

namespace {

// The length of the code that starts at `at`, or 0 where none does.
qsizetype codeLength(QStringView format, qsizetype at)
{
    if (format[at] != u'%')
        return 0;
    qsizetype end = at + 1;
    if (end < format.size() && QStringView(u"-_0^#").contains(format[end]))
        ++end;
    const QStringView conversions(u"aAbBcCdDeFgGhHIjklmMpPrRsSTuUVwWxXyYzZ");
    return end < format.size() && conversions.contains(format[end]) ? end - at + 1 : 0;
}

} // namespace

std::vector<FormatPart> formatParts(QStringView format)
{
    std::vector<FormatPart> parts;
    for (qsizetype at = 0; at < format.size();) {
        if (const qsizetype length = codeLength(format, at)) {
            parts.push_back({ format.sliced(at, length).toString(), true });
            at += length;
            continue;
        }
        if (parts.empty() || parts.back().code)
            parts.push_back({ });
        parts.back().text += format[at];
        at += format.sliced(at).startsWith(u"%%") ? 2 : 1;
    }
    return parts;
}

QString formatted(QStringView format, const QDateTime& time)
{
    // QApplication sets the user's locale, so plain strftime would not give English.
    static const locale_t english = newlocale(LC_ALL_MASK, "C", nullptr);
    const time_t seconds = time.toSecsSinceEpoch();
    tm local { };
    localtime_r(&seconds, &local);
    QString text;
    for (const FormatPart& part : formatParts(format)) {
        if (!part.code) {
            text += part.text;
            continue;
        }
        char buffer[128];
        const size_t length
            = strftime_l(buffer, sizeof buffer, part.text.toLatin1().constData(), &local, english);
        text += QString::fromUtf8(buffer, qsizetype(length));
    }
    return text;
}

bool showsSeconds(QStringView format)
{
    const QDateTime ten(QDate(2026, 3, 9), QTime(10, 0));
    return formatted(format, ten) != formatted(format, ten.addSecs(1));
}
