#include "widgets/mediaformat.h"
#include "media/player.h"
#include "widgets/medialayout.h"

#include <QUrl>

#include <algorithm>
#include <iterator>

using namespace Qt::StringLiterals;

namespace {

QString text(const Player& player, const QString& key)
{
    return player.metadata.value(key).toString();
}

QString list(const Player& player, const QString& key)
{
    return joinedList(player.metadata.value(key));
}

struct Field {
    QStringView name;
    QString (*value)(const Player&);
};

struct Tag {
    QStringView text;
    bool Run::* flag;
    bool on;
};

constexpr Tag tags[] {
    { u"<b>", &Run::bold, true },
    { u"</b>", &Run::bold, false },
    { u"<i>", &Run::italic, true },
    { u"</i>", &Run::italic, false },
};

constexpr Field fields[] {
    { u"title", [](const Player& p) { return p.title; } },
    { u"artist", [](const Player& p) { return p.artist; } },
    { u"album", [](const Player& p) { return text(p, u"xesam:album"_s); } },
    { u"albumartist", [](const Player& p) { return list(p, u"xesam:albumArtist"_s); } },
    { u"track", [](const Player& p) { return text(p, u"xesam:trackNumber"_s); } },
    { u"disc", [](const Player& p) { return text(p, u"xesam:discNumber"_s); } },
    { u"year", [](const Player& p) { return text(p, u"xesam:contentCreated"_s).left(4); } },
    { u"genre", [](const Player& p) { return list(p, u"xesam:genre"_s); } },
    { u"composer", [](const Player& p) { return list(p, u"xesam:composer"_s); } },
    { u"length", [](const Player& p) { return p.length ? trackTime(*p.length) : QString(); } },
    { u"filename", [](const Player& p) { return QUrl(text(p, u"xesam:url"_s)).fileName(); } },
};

// A % that opens no field is kept, and the next field may start right after it.
QString fill(QStringView format, const Player& player)
{
    QString line;
    for (;;) {
        const qsizetype open = format.indexOf(u'%');
        const qsizetype close = open < 0 ? -1 : format.indexOf(u'%', open + 1);
        if (close < 0)
            break;
        line += format.first(open);
        const auto field
            = std::ranges::find(fields, format.sliced(open + 1, close - open - 1), &Field::name);
        if (field == std::end(fields)) {
            line += u'%';
            format = format.sliced(open + 1);
        } else {
            line += field->value(player);
            format = format.sliced(close + 1);
        }
    }
    line += format;
    return line;
}

void append(std::vector<Run>& runs, const Run& run)
{
    if (run.text.isEmpty())
        return;
    if (!runs.empty() && runs.back().bold == run.bold && runs.back().italic == run.italic)
        runs.back().text += run.text;
    else
        runs.push_back(run);
}

} // namespace

QStringList mediaFields()
{
    QStringList names;
    for (const Field& field : fields)
        names.append(field.name.toString());
    return names;
}

// Tags split the format before fields are filled in, so that a value is never read as markup.
std::vector<Run> formatLine(QStringView format, const Player& player)
{
    std::vector<Run> runs;
    Run style;
    qsizetype start = 0;
    for (qsizetype at = format.indexOf(u'<'); at >= 0; at = format.indexOf(u'<', at + 1)) {
        const auto tag = std::ranges::find_if(tags,
            [&](const Tag& candidate) { return format.sliced(at).startsWith(candidate.text); });
        if (tag == std::end(tags))
            continue;
        style.text = fill(format.sliced(start, at - start), player);
        append(runs, style);
        style.*tag->flag = tag->on;
        start = at + tag->text.size();
    }
    style.text = fill(format.sliced(start), player);
    append(runs, style);
    return runs;
}

std::vector<Run> scrollText(const std::vector<Run>& runs)
{
    std::vector<Run> text;
    for (const QString& after : { u" ...   "_s, u" ...   "_s, u" ...  "_s }) {
        for (const Run& run : runs)
            append(text, run);
        append(text, { after });
    }
    return text;
}

qsizetype characters(const std::vector<Run>& runs)
{
    qsizetype count = 0;
    for (const Run& run : runs)
        count += run.text.size();
    return count;
}

std::vector<Run> rotated(const std::vector<Run>& runs, qsizetype by)
{
    std::vector<Run> head;
    std::vector<Run> result;
    for (const Run& run : runs) {
        qsizetype cut = std::clamp<qsizetype>(by, 0, run.text.size());
        // Not between the halves of a surrogate pair.
        if (cut > 0 && cut < run.text.size() && run.text[cut - 1].isHighSurrogate())
            ++cut;
        append(head, { run.text.first(cut), run.bold, run.italic });
        append(result, { run.text.sliced(cut), run.bold, run.italic });
        by -= cut;
    }
    for (const Run& run : head)
        append(result, run);
    return result;
}
