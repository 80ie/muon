#include "media/player.h"
#include "widgets/mediaformat.h"

#include <QTest>

using namespace Qt::StringLiterals;

namespace {

Player track(const QVariantMap& metadata)
{
    Player player;
    applyProperties(player, { { u"Metadata"_s, metadata } }, { });
    return player;
}

Player full()
{
    return track({ { u"xesam:title"_s, u"Roygbiv"_s },
        { u"xesam:artist"_s, QStringList { u"Boards of Canada"_s } },
        { u"xesam:album"_s, u"Music Has the Right to Children"_s },
        { u"xesam:albumArtist"_s, QStringList { u"Boards of Canada"_s, QString(), u"Warp"_s } },
        { u"xesam:trackNumber"_s, 4 }, { u"xesam:discNumber"_s, 1 },
        { u"xesam:contentCreated"_s, u"1998-04-20T00:00:00Z"_s },
        { u"xesam:genre"_s, QStringList { u"Electronic"_s, u"IDM"_s } },
        { u"xesam:composer"_s, u"Michael Sandison"_s },
        { u"mpris:length"_s, qlonglong(151'000'000) },
        { u"xesam:url"_s, u"file:///music/04%20Roygbiv.flac"_s } });
}

} // namespace

class MediaFormatTest : public QObject {
    Q_OBJECT

private slots:
    void line_data()
    {
        QTest::addColumn<QString>("format");
        QTest::addColumn<QString>("line");
        QTest::newRow("title and artist")
            << u"%title% — %artist%"_s << u"Roygbiv — Boards of Canada"_s;
        QTest::newRow("numbers") << u"%disc%.%track% %album%"_s
                                 << u"1.4 Music Has the Right to Children"_s;
        QTest::newRow("lists") << u"%albumartist%: %genre%"_s
                               << u"Boards of Canada, Warp: Electronic, IDM"_s;
        QTest::newRow("list as a string") << u"%composer%"_s << u"Michael Sandison"_s;
        QTest::newRow("year") << u"(%year%)"_s << u"(1998)"_s;
        QTest::newRow("length") << u"%length%"_s << u"2:31"_s;
        QTest::newRow("filename") << u"%filename%"_s << u"04 Roygbiv.flac"_s;
        QTest::newRow("empty") << QString() << QString();
        QTest::newRow("unknown") << u"%nope% %title%"_s << u"%nope% Roygbiv"_s;
        QTest::newRow("lone") << u"100% %title%"_s << u"100% Roygbiv"_s;
        QTest::newRow("doubled") << u"%%title%%"_s << u"%Roygbiv%"_s;
        QTest::newRow("unclosed") << u"%title"_s << u"%title"_s;
        QTest::newRow("only a %") << u"%"_s << u"%"_s;
    }

    void line()
    {
        QFETCH(QString, format);
        QFETCH(QString, line);
        QCOMPARE(formatLine(format, full()), line);
    }

    void missingFieldsAreEmpty()
    {
        const Player bare = track({ { u"xesam:title"_s, u"T"_s } });
        QCOMPARE(formatLine(u"%title% (%year%)", bare), u"T ()"_s);
        QCOMPARE(formatLine(u"%artist%%album%%albumartist%%track%%disc%%genre%%composer%", bare),
            QString());
        QCOMPARE(formatLine(u"%length%%filename%", bare), QString());
    }

    void titleFallsBackToTheFile()
    {
        const Player untitled = track({ { u"xesam:url"_s, u"file:///music/a%20b.ogg"_s } });
        QCOMPARE(formatLine(u"%title% %filename%", untitled), u"a b.ogg a b.ogg"_s);
    }
};

QTEST_GUILESS_MAIN(MediaFormatTest)
#include "mediaformat_test.moc"
