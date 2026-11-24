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

} // namespace

QStringList mediaFields()
{
    QStringList names;
    for (const Field& field : fields)
        names.append(field.name.toString());
    return names;
}

// A % that opens no field is kept, and the next field may start right after it.
QString formatLine(QStringView format, const Player& player)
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
