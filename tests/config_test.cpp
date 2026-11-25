#include "panel/config.h"

#include <QFile>
#include <QRegularExpression>
#include <QTemporaryDir>
#include <QTest>

namespace {

bool writeText(const QString& path, const QByteArray& text)
{
    QFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(text) == text.size();
}

std::optional<Config> loadText(const QByteArray& text)
{
    const QTemporaryDir dir;
    const QString path = dir.filePath("config.ini");
    return writeText(path, text) ? loadConfig(path) : std::nullopt;
}

} // namespace

class ConfigTest : public QObject {
    Q_OBJECT

private slots:
    void roundTrip_data()
    {
        QTest::addColumn<Config>("config");
        QTest::newRow("defaults") << Config();
        Config changed;
        changed.side = Qt::LeftEdge;
        changed.width = 233;
        changed.spacing = 20;
        changed.scale = 2;
        changed.widgets = QStringList { "tasks", "clock", "media" };
        changed.poppedOut = QStringList { "media" };
        changed.windowPositions = { { "media", QPoint(1220, 300) }, { "clock", QPoint(-4, 0) } };
        changed.clockFormats = QStringList { "HH:mm:ss", "MM.dd.yyyy\ndddd", "dddd, MMM d" };
        changed.worldviewPager = true;
        changed.worldviewCurrentDesk = true;
        changed.worldviewDeskHeight = 100;
        changed.tasksTile = 60;
        changed.tasksThumbnailHeight = 100;
        changed.tasksThumbnailFloor = 40;
        changed.mediaSource = "vlc";
        changed.mediaTitle = "%artist% - %title%";
        changed.mediaSubtitle = "%album% (%year%)";
        changed.mediaButtonHeight = 30;
        changed.mediaTrackbar = true;
        changed.soundOutputs
            = { { "alsa_output.usb-0d8c_USB_Sound_Device-00.iec958-stereo", { "", "Desk, left" } },
                  { "alsa_output.pci-0000_00_1f.3.analog-stereo",
                      { "/usr/share/icons/x y/audio.png", "" } } };
        changed.soundIconSize = 32;
        changed.exportOnSave = true;
        QTest::newRow("changed") << changed;
        Config empty;
        empty.widgets.clear();
        QTest::newRow("no widgets") << empty;
        Config noLines;
        noLines.mediaTitle.clear();
        noLines.mediaSubtitle.clear();
        QTest::newRow("no media lines") << noLines;
    }

    void roundTrip()
    {
        QFETCH(Config, config);
        const QTemporaryDir dir;
        const QString path = dir.filePath("config.ini");
        QVERIFY(saveConfig(config, path));
        const std::optional<Config> loaded = loadConfig(path);
        QVERIFY(loaded);
        QVERIFY(*loaded == config);
    }

    void emptyLooksAreDropped()
    {
        const std::optional<Config> loaded
            = loadText("[sound]\na\\icon=\na\\name=\nb\\name=Phones\n");
        QVERIFY(loaded);
        QCOMPARE(loaded->soundOutputs.size(), 1u);
        QVERIFY(loaded->soundOutputs.contains("b"));
    }

    void missingKeysKeepDefaults_data()
    {
        QTest::addColumn<QByteArray>("text");
        QTest::addColumn<Config>("expected");
        Config left;
        left.side = Qt::LeftEdge;
        QTest::newRow("side") << QByteArray("[panel]\nside=left\n") << left;
        Config roomy;
        roomy.spacing = 10;
        QTest::newRow("spacing") << QByteArray("[panel]\nspacing=10\n") << roomy;
    }

    void missingKeysKeepDefaults()
    {
        QFETCH(QByteArray, text);
        QFETCH(Config, expected);
        const std::optional<Config> loaded = loadText(text);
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
        QTest::newRow("tile") << QByteArray("[tasks]\ntile=big\n");
        QTest::newRow("thumbnail") << QByteArray("[tasks]\nthumbnail=0\n");
        QTest::newRow("pop-out position") << QByteArray("[popout]\nmedia=12\n");
        QTest::newRow("floor") << QByteArray("[tasks]\nfloor=0\n");
        QTest::newRow("pager") << QByteArray("[worldview]\npager=sometimes\n");
        QTest::newRow("current desk") << QByteArray("[worldview]\ncurrentDesk=yes\n");
        QTest::newRow("desk height") << QByteArray("[worldview]\ndeskHeight=0\n");
        QTest::newRow("button height") << QByteArray("[media]\nbuttonHeight=0\n");
        QTest::newRow("trackbar") << QByteArray("[media]\ntrackbar=yes\n");
        QTest::newRow("format") << QByteArray("[panel]\nformat=new\n");
        QTest::newRow("icon size") << QByteArray("[sound]\niconSize=big\n");
        QTest::newRow("small icon size") << QByteArray("[sound]\niconSize=15\n");
        QTest::newRow("large icon size") << QByteArray("[sound]\niconSize=49\n");
    }

    void badValuesAreRejected()
    {
        QFETCH(QByteArray, text);
        QTest::ignoreMessage(QtWarningMsg,
            QRegularExpression("bad (panel|tasks|popout|clock|worldview|media|sound)/"));
        QVERIFY(!loadText(text));
    }

    void emptyFormatsFallBackToTheDefault_data()
    {
        QTest::addColumn<QByteArray>("text");
        QTest::newRow("none") << QByteArray("[clock]\nformats=\n");
        QTest::newRow("absent") << QByteArray("[panel]\nside=right\n");
        QTest::newRow("empty strings") << QByteArray("[clock]\nformats=\"\", \"\"\n");
    }

    void emptyFormatsFallBackToTheDefault()
    {
        QFETCH(QByteArray, text);
        const std::optional<Config> loaded = loadText(text);
        QVERIFY(loaded);
        QCOMPARE(loaded->clockFormats, Config().clockFormats);
    }

    void emptyFormatsAreDropped()
    {
        const std::optional<Config> loaded = loadText("[clock]\nformats=HH:mm, , hh:mm AP\n");
        QVERIFY(loaded);
        QCOMPARE(loaded->clockFormats, (QStringList { "HH:mm", "hh:mm AP" }));
    }

    void saveDropsTheOldClockKeys()
    {
        const QTemporaryDir dir;
        const QString path = dir.filePath("config.ini");
        QVERIFY(writeText(path, "[clock]\ntime=HH:mm\ndate=dddd\ntimeSize=big\ndateSize=0\n"));
        const std::optional<Config> config = loadConfig(path);
        QVERIFY(config);
        QCOMPARE(config->clockFormats, Config().clockFormats);
        QVERIFY(saveConfig(*config, path));
        QFile file(path);
        QVERIFY(file.open(QIODevice::ReadOnly));
        const QByteArray text = file.readAll();
        QVERIFY(!text.contains("\ntime="));
        QVERIFY(!text.contains("\ndate="));
        QVERIFY(!text.contains("timeSize"));
        QVERIFY(!text.contains("dateSize"));
        QVERIFY(text.contains("formats="));
    }

    void saveDropsTheMediaSizes()
    {
        const QTemporaryDir dir;
        const QString path = dir.filePath("config.ini");
        QVERIFY(writeText(path, "[media]\ntitleSize=12\nsubtitleSize=big\nbuttonHeight=22\n"));
        const std::optional<Config> config = loadConfig(path);
        QVERIFY(config);
        QCOMPARE(config->mediaButtonHeight, 22);
        QVERIFY(saveConfig(*config, path));
        QFile file(path);
        QVERIFY(file.open(QIODevice::ReadOnly));
        const QByteArray text = file.readAll();
        QVERIFY(!text.contains("titleSize"));
        QVERIFY(!text.contains("subtitleSize"));
        QVERIFY(text.contains("buttonHeight=22"));
    }

    void saveDropsTheSeparatorKeys()
    {
        const QTemporaryDir dir;
        const QString path = dir.filePath("config.ini");
        QVERIFY(writeText(path, "[panel]\nseparator=ridge\nseparatorHeight=3\n"));
        const std::optional<Config> config = loadConfig(path);
        QVERIFY(config);
        QCOMPARE(config->spacing, Config().spacing);
        QVERIFY(saveConfig(*config, path));
        QFile file(path);
        QVERIFY(file.open(QIODevice::ReadOnly));
        const QByteArray text = file.readAll();
        QVERIFY(!text.contains("separator="));
        QVERIFY(!text.contains("separatorHeight"));
        QVERIFY(text.contains("spacing=0"));
    }

    void saveDropsTheBottomKeys()
    {
        const QTemporaryDir dir;
        const QString path = dir.filePath("config.ini");
        QVERIFY(writeText(path, "[tasks]\ntile=60\npinnedAtBottom=true\nminimizedAtBottom=yes\n"));
        const std::optional<Config> config = loadConfig(path);
        QVERIFY(config);
        QCOMPARE(config->tasksTile, 60);
        QVERIFY(saveConfig(*config, path));
        QFile file(path);
        QVERIFY(file.open(QIODevice::ReadOnly));
        const QByteArray text = file.readAll();
        QVERIFY(!text.contains("AtBottom"));
        QVERIFY(text.contains("tile=60"));
    }

    void unsetDeskHeightIsDropped()
    {
        const QTemporaryDir dir;
        const QString path = dir.filePath("config.ini");
        Config config;
        config.worldviewDeskHeight = 100;
        QVERIFY(saveConfig(config, path));
        config.worldviewDeskHeight.reset();
        QVERIFY(saveConfig(config, path));
        const std::optional<Config> loaded = loadConfig(path);
        QVERIFY(loaded);
        QVERIFY(!loaded->worldviewDeskHeight);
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
    }

    void soundFollowsMedia()
    {
        QFETCH(QByteArray, text);
        QFETCH(QStringList, widgets);
        const std::optional<Config> loaded = loadText(text);
        QVERIFY(loaded);
        QCOMPARE(loaded->widgets, widgets);
    }

    void soundStaysDockedBesidePoppedMedia()
    {
        const std::optional<Config> loaded
            = loadText("[panel]\nwidgets=media, tray\npopped=media\n");
        QVERIFY(loaded);
        QCOMPARE(loaded->widgets, (QStringList { "media", "sound", "tray" }));
        QCOMPARE(loaded->poppedOut, QStringList { "media" });
    }

    void removedSoundStaysRemoved()
    {
        const QTemporaryDir dir;
        const QString path = dir.filePath("config.ini");
        QVERIFY(writeText(path, "[panel]\nwidgets=clock, media\n"));
        std::optional<Config> config = loadConfig(path);
        QVERIFY(config);
        config->widgets.removeAll("sound");
        QVERIFY(saveConfig(*config, path));
        const std::optional<Config> loaded = loadConfig(path);
        QVERIFY(loaded);
        QCOMPARE(loaded->widgets, (QStringList { "clock", "media" }));
    }
};

QTEST_GUILESS_MAIN(ConfigTest)
#include "config_test.moc"
