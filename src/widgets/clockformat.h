#pragma once

#include <QString>
#include <QStringView>

#include <vector>

class QDateTime;

// A piece of a strftime format: literal text, or one code.
struct FormatPart {
    QString text;
    bool code = false;

    bool operator==(const FormatPart&) const = default;
};

// `format` as its codes and the text between them, `%%` read as `%`.
std::vector<FormatPart> formatParts(QStringView format);
// `format` at `time`, in English.
QString formatted(QStringView format, const QDateTime& time);
// Whether `format` changes from one second to the next.
bool showsSeconds(QStringView format);
