#include "panel/configini.h"
#include "panel/configtoml.h"

#include <QFile>
#include <QRegularExpression>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;

namespace {

bool writeText(const QString& path, const QByteArray& text)
{
    QFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(text) == text.size();
}

std::optional<Config> importText(const QByteArray& text)
{
    const QTemporaryDir dir;
    const QString path = dir.filePath("config.ini");
    return writeText(path, text) ? importConfigIni(path) : std::nullopt;
}

} // namespace

class ConfigIniTest : public QObject {
    Q_OBJECT

private slots:
    void missingKeysKeepDefaults_data()
    {
        QTest::addColumn<QByteArray>("text");
        QTest::addColumn<Config>("expected");
        Config left;
        left.shelves = { { Qt::LeftEdge, left.shelves.at(Qt::RightEdge) } };
        QTest::newRow("side") << QByteArray("[panel]\nside=left\n") << left;
        Config roomy;
        roomy.shelves[Qt::RightEdge].spacing = 10;
        QTest::newRow("spacing") << QByteArray("[panel]\nspacing=10\n") << roomy;
    }

    void missingKeysKeepDefaults()
    {
        QFETCH(QByteArray, text);
        QFETCH(Config, expected);
        const std::optional<Config> loaded = importText(text);
        QVERIFY(loaded);
        QVERIFY(*loaded == expected);
    }

    void badValuesAreRejected_data()
    {
        QTest::addColumn<QByteArray>("text");
        QTest::newRow("side") << QByteArray("[panel]\nside=top\n");
        QTest::newRow("width") << QByteArray("[panel]\nwidth=wide\n");
        QTest::newRow("spacing") << QByteArray("[panel]\nspacing=wide\n");
        QTest::newRow("negative spacing") << QByteArray("[panel]\nspacing=-1\n");
        QTest::newRow("large spacing") << QByteArray("[panel]\nspacing=21\n");
        QTest::newRow("scale") << QByteArray("[panel]\nscale=1.5\n");
        QTest::newRow("no scale") << QByteArray("[panel]\nscale=0\n");
        QTest::newRow("large scale") << QByteArray("[panel]\nscale=5\n");
        QTest::newRow("pop-out position") << QByteArray("[popout]\nmedia=12\n");
        QTest::newRow("format") << QByteArray("[panel]\nformat=new\n");
    }

    void badValuesAreRejected()
    {
        QFETCH(QByteArray, text);
        QTest::ignoreMessage(QtWarningMsg, QRegularExpression("bad (panel|popout)/"));
        QVERIFY(!importText(text));
    }

    void anUnreadableFileIsRejected()
    {
        QTest::ignoreMessage(QtWarningMsg, QRegularExpression("no-such\\.ini: cannot read"));
        QVERIFY(!importConfigIni(u"/no-such.ini"_s));
    }

    void windowPositionsAreRead()
    {
        const std::optional<Config> loaded = importText("[popout]\nmedia=1220, 300\nclock=-4, 0\n");
        QVERIFY(loaded);
        QCOMPARE(loaded->windowPositions,
            (std::map<QString, QPoint> {
                { "media", QPoint(1220, 300) }, { "clock", QPoint(-4, 0) } }));
    }

    void itemGroupsAreKeptAsTheFileHasThem()
    {
        const std::optional<Config> loaded
            = importText("[panel]\nwidgets=clock\n"
                         "[exports]\nonsave=true\n"
                         "[clock]\nformats=HH:mm, hh:mm AP\ntime=old\n"
                         "[sound]\na\\icon=\na\\name=Phones\niconSize=big\n");
        QVERIFY(loaded);
        QVERIFY(loaded->exportOnSave);
        QCOMPARE(loaded->items.size(), 2u);
        QCOMPARE(loaded->settings("clock").value("formats"),
            QVariant(QStringList { "HH:mm", "hh:mm AP" }));
        QCOMPARE(loaded->settings("clock").value("time"), QVariant("old"));
        QCOMPARE(loaded->settings("sound").value("a/icon"), QVariant(""));
        QCOMPARE(loaded->settings("sound").value("a/name"), QVariant("Phones"));
        QCOMPARE(loaded->settings("sound").value("iconSize"), QVariant("big"));
        QVERIFY(loaded->settings("tasks").isEmpty());
        QCOMPARE(loaded->typeOf("sound"), QString("sound"));
    }

    void valuesTakeTheFormTheFileKeeps_data()
    {
        QTest::addColumn<QByteArray>("value");
        QTest::addColumn<QVariant>("typed");
        QTest::newRow("number") << QByteArray("28") << QVariant(qlonglong(28));
        QTest::newRow("negative") << QByteArray("-5") << QVariant(qlonglong(-5));
        QTest::newRow("zero") << QByteArray("0") << QVariant(qlonglong(0));
        QTest::newRow("true") << QByteArray("true") << QVariant(true);
        QTest::newRow("false") << QByteArray("false") << QVariant(false);
        QTest::newRow("leading zeros") << QByteArray("007") << QVariant(u"007"_s);
        QTest::newRow("plus") << QByteArray("+5") << QVariant(u"+5"_s);
        QTest::newRow("negative zero") << QByteArray("-0") << QVariant(u"-0"_s);
        QTest::newRow("fraction") << QByteArray("1.5") << QVariant(u"1.5"_s);
        QTest::newRow("word") << QByteArray("spotify") << QVariant(u"spotify"_s);
        QTest::newRow("capital") << QByteArray("True") << QVariant(u"True"_s);
        QTest::newRow("empty") << QByteArray() << QVariant(QString());
        QTest::newRow("list") << QByteArray("a, 1") << QVariant(QStringList { "a", "1" });
    }

    void valuesTakeTheFormTheFileKeeps()
    {
        QFETCH(QByteArray, value);
        QFETCH(QVariant, typed);
        const std::optional<Config> loaded = importText("[media]\nkey=" + value + "\n");
        QVERIFY(loaded);
        const QVariant read = loaded->settings("media").value("key");
        QCOMPARE(read.metaType(), typed.metaType());
        QCOMPARE(read, typed);
    }

    void soundFollowsMedia_data()
    {
        QTest::addColumn<QByteArray>("text");
        QTest::addColumn<QStringList>("widgets");
        QTest::newRow("after media") << QByteArray("[panel]\nwidgets=clock, media, tray\n")
                                     << QStringList { "clock", "media", "sound", "tray" };
        QTest::newRow("no media") << QByteArray("[panel]\nwidgets=clock, tray\n")
                                  << QStringList { "clock", "tray" };
        QTest::newRow("placed already") << QByteArray("[panel]\nwidgets=sound, clock, media\n")
                                        << QStringList { "sound", "clock", "media" };
        QTest::newRow("format 1") << QByteArray("[panel]\nformat=1\nwidgets=clock, media\n")
                                  << QStringList { "clock", "media" };
    }

    void soundFollowsMedia()
    {
        QFETCH(QByteArray, text);
        QFETCH(QStringList, widgets);
        const std::optional<Config> loaded = importText(text);
        QVERIFY(loaded);
        QCOMPARE(loaded->shelves.at(Qt::RightEdge).items, widgets);
    }

    void soundStaysDockedBesidePoppedMedia()
    {
        const std::optional<Config> loaded
            = importText("[panel]\nwidgets=media, tray\npopped=media\n");
        QVERIFY(loaded);
        QCOMPARE(
            loaded->shelves.at(Qt::RightEdge).items, (QStringList { "media", "sound", "tray" }));
        QCOMPARE(loaded->poppedOut, QStringList { "media" });
    }

    void anImportSurvivesTheNewFile()
    {
        const std::optional<Config> imported
            = importText("[exports]\nonsave=true\n"
                         "[media]\nbuttonHeight=28\nsource=spotify\nsubtitle=<b>%artist%</b>\n"
                         "title=%title%\n"
                         "[panel]\nformat=1\npopped=\nscale=1\nside=left\nspacing=4\n"
                         "widgets=clock, worldview, tasks, separator, media, sound, tray\n"
                         "width=179\n"
                         "[sound]\nalsa_output.pci-0000_00_1f.3.analog-stereo\\icon=audio-headset\n"
                         "alsa_output.pci-0000_00_1f.3.analog-stereo\\name=Headphones\n"
                         "[tasks]\nfloor=80\nthumbnail=136\ntile=40\n"
                         "[worldview]\ncurrentDesk=true\ndeskHeight=90\n");
        QVERIFY(imported);
        const QTemporaryDir dir;
        const QString path = dir.filePath("config.toml");
        QVERIFY(saveConfig(*imported, path));
        const std::optional<Config> read = loadConfig(path);
        QVERIFY(read);
        QVERIFY(*read == *imported);
    }
};

QTEST_GUILESS_MAIN(ConfigIniTest)
#include "configini_test.moc"
