#include "media/player.h"
#include "paint/font.h"
#include "widgets/itemstore.h"
#include "widgets/media.h"
#include "widgets/mediaformat.h"

#include <QTest>

using namespace Qt::StringLiterals;

using Runs = std::vector<Run>;

// So that a failed comparison shows the runs, bold marked b and italic i.
char* toString(const Runs& runs)
{
    QStringList shown;
    for (const Run& run : runs)
        shown.append(u"%1%2\"%3\""_s.arg(
            run.bold ? u"b"_s : QString(), run.italic ? u"i"_s : QString(), run.text));
    return QTest::toString(shown.join(u", "));
}

namespace {

Runs plain(const QString& text)
{
    if (text.isEmpty())
        return { };
    return { Run { text } };
}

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
        QCOMPARE(formatLine(format, full()), plain(line));
    }

    void markup_data()
    {
        QTest::addColumn<QString>("format");
        QTest::addColumn<Runs>("runs");
        QTest::newRow("bold") << u"<b>%title%</b> %artist%"_s
                              << Runs { { u"Roygbiv"_s, true }, { u" Boards of Canada"_s } };
        QTest::newRow("nested") << u"<b>a<i>b</i>c</b>"_s
                                << Runs { { u"a"_s, true }, { u"b"_s, true, true },
                                       { u"c"_s, true } };
        QTest::newRow("overlapping") << u"<b>a<i>b</b>c</i>d"_s
                                     << Runs { { u"a"_s, true }, { u"b"_s, true, true },
                                            { u"c"_s, false, true }, { u"d"_s } };
        QTest::newRow("unclosed") << u"a<i>%year%"_s
                                  << Runs { { u"a"_s }, { u"1998"_s, false, true } };
        QTest::newRow("stray close") << u"a</b>b"_s << plain(u"ab"_s);
        QTest::newRow("opened twice")
            << u"<b>a<b>b</b>c"_s << Runs { { u"ab"_s, true }, { u"c"_s } };
        QTest::newRow("other tags")
            << u"<u>a</u> <B>b</B> <b c"_s << plain(u"<u>a</u> <B>b</B> <b c"_s);
        QTest::newRow("lone <") << u"1 < 2 <"_s << plain(u"1 < 2 <"_s);
        QTest::newRow("only tags") << u"<b><i></i></b>"_s << Runs();
    }

    void markup()
    {
        QFETCH(QString, format);
        QFETCH(Runs, runs);
        QCOMPARE(formatLine(format, full()), runs);
    }

    void emptyRunsAreDropped()
    {
        const Player bare = track({ { u"xesam:title"_s, u"T"_s } });
        QCOMPARE(formatLine(u"a<b>%album%</b>b<i>%genre%</i>", bare), plain(u"ab"_s));
    }

    void valuesAreNotMarkup()
    {
        const Player tagged = track({ { u"xesam:title"_s, u"<b>T</b>"_s } });
        QCOMPARE(formatLine(u"<i>%title%</i>", tagged), (Runs { { u"<b>T</b>"_s, false, true } }));
    }

    void missingFieldsAreEmpty()
    {
        const Player bare = track({ { u"xesam:title"_s, u"T"_s } });
        QCOMPARE(formatLine(u"%title% (%year%)", bare), plain(u"T ()"_s));
        QCOMPARE(formatLine(u"%artist%%album%%albumartist%%track%%disc%%genre%%composer%", bare),
            Runs());
        QCOMPARE(formatLine(u"%length%%filename%", bare), Runs());
    }

    void scrollTextRepeatsThreeTimes()
    {
        QCOMPARE(scrollText(plain(u"CD"_s)), plain(u"CD ...   CD ...   CD ...  "_s));
        QCOMPARE(characters(scrollText(plain(u"CD"_s))), 3 * 2 + 7 + 7 + 6);
    }

    void scrollTextKeepsStyles()
    {
        const Run bold { u"a"_s, true, false };
        QCOMPARE(scrollText({ bold }),
            (Runs { bold, { u" ...   "_s }, bold, { u" ...   "_s }, bold, { u" ...  "_s } }));
    }

    void rotatedMovesTheFrontToTheBack_data()
    {
        QTest::addColumn<int>("by");
        QTest::addColumn<Runs>("rotated");
        const Run bold { u"ab"_s, true, false };
        QTest::newRow("none") << 0 << Runs { bold, { u"cd"_s } };
        QTest::newRow("into a run")
            << 1 << Runs { { u"b"_s, true, false }, { u"cd"_s }, { u"a"_s, true, false } };
        QTest::newRow("a run") << 2 << Runs { { u"cd"_s }, bold };
        QTest::newRow("between") << 3 << Runs { { u"d"_s }, bold, { u"c"_s } };
        QTest::newRow("all") << 4 << Runs { bold, { u"cd"_s } };
    }

    void rotatedMovesTheFrontToTheBack()
    {
        QFETCH(int, by);
        QFETCH(Runs, rotated);
        QCOMPARE(::rotated({ { u"ab"_s, true, false }, { u"cd"_s } }, by), rotated);
    }

    void rotatedKeepsSurrogatePairsWhole()
    {
        const Runs emoji = plain(u"a\U0001F600b"_s);
        QCOMPARE(rotated(emoji, 1), plain(u"\U0001F600ba"_s));
        QCOMPARE(rotated(emoji, 2), plain(u"ba\U0001F600"_s));
        QCOMPARE(rotated(emoji, 3), plain(u"ba\U0001F600"_s));
    }

    void titleFallsBackToTheFile()
    {
        const Player untitled = track({ { u"xesam:url"_s, u"file:///music/a%20b.ogg"_s } });
        QCOMPARE(formatLine(u"%title% %filename%", untitled), plain(u"a b.ogg a b.ogg"_s));
    }

    void settingsComeFromTheStore()
    {
        ItemStore store(u"media"_s,
            { { u"source"_s, u"vlc"_s }, { u"title"_s, u"%artist% - %title%"_s },
                { u"subtitle"_s, u"%album% (%year%)"_s }, { u"buttonWidthShare"_s, u"90"_s },
                { u"buttonHeightShare"_s, u"120"_s }, { u"trackbar"_s, u"true"_s },
                { u"titleFont"_s, u"Text"_s }, { u"titleStyle"_s, u"Bold"_s },
                { u"titleQuality"_s, u"smooth"_s }, { u"titlePoints"_s, u"14"_s },
                { u"alignment"_s, u"center"_s } });
        QCOMPARE(readMediaSettings(store),
            (MediaSettings { u"vlc"_s, u"%artist% - %title%"_s, u"%album% (%year%)"_s,
                { u"Text"_s, u"Bold"_s, paint::FontQuality::Smooth, 14 }, 90, 120, true,
                MediaAlignment::Center }));
        ItemStore empty(u"media"_s, { });
        QCOMPARE(readMediaSettings(empty), MediaSettings());
    }

    void fontLeavesEveryPartUnset()
    {
        ItemStore store(u"media"_s, { });
        QCOMPARE(readMediaSettings(store).font, paint::FontParts());
    }

    void emptyLinesStayEmpty()
    {
        ItemStore store(u"media"_s, { { u"title"_s, QString() }, { u"subtitle"_s, QString() } });
        const MediaSettings settings = readMediaSettings(store);
        QVERIFY(settings.title.isEmpty());
        QVERIFY(settings.subtitle.isEmpty());
    }

    void badSettingsFallBack_data()
    {
        QTest::addColumn<QString>("key");
        QTest::addColumn<QString>("text");
        QTest::newRow("button width") << u"buttonWidthShare"_s << u"24"_s;
        QTest::newRow("button height") << u"buttonHeightShare"_s << u"151"_s;
        QTest::newRow("text for a button height") << u"buttonHeightShare"_s << u"tall"_s;
        QTest::newRow("trackbar") << u"trackbar"_s << u"yes"_s;
    }

    void badSettingsFallBack()
    {
        QFETCH(QString, key);
        QFETCH(QString, text);
        ItemStore store(u"media"_s, { { key, text } });
        QTest::ignoreMessage(QtWarningMsg, qPrintable(u"media/%1: bad value"_s.arg(key)));
        QCOMPARE(readMediaSettings(store), MediaSettings());
    }

    void aBadAlignmentIsLeft()
    {
        ItemStore store(u"media"_s, { { u"alignment"_s, u"justified"_s } });
        QCOMPARE(readMediaSettings(store).alignment, MediaAlignment::Left);
    }

    void theOldKeysAreDropped()
    {
        ItemStore store(u"media"_s,
            { { u"buttonHeight"_s, u"22"_s }, { u"titleSize"_s, u"12"_s },
                { u"subtitleSize"_s, u"big"_s }, { u"subtitleFont"_s, u"Text"_s },
                { u"subtitleStyle"_s, u"Bold"_s }, { u"subtitleQuality"_s, u"smooth"_s },
                { u"subtitlePoints"_s, u"6"_s } });
        QCOMPARE(readMediaSettings(store), MediaSettings());
        QVERIFY(store.values().isEmpty());
    }
};

QTEST_GUILESS_MAIN(MediaFormatTest)
#include "mediaformat_test.moc"
