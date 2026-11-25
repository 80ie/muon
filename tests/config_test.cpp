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
        changed.items = {
            { "clock",
                { { },
                    { { "formats",
                        QStringList { "HH:mm:ss", "MM.dd.yyyy\ndddd", "dddd, MMM d" } } } } },
            { "tasks", { { }, { { "tile", "60" }, { "floor", "40" } } } },
            { "media", { { }, { { "title", "%artist% - %title%" }, { "subtitle", "" } } } },
            { "sound",
                { { },
                    { { "iconSize", "32" },
                        { "alsa_output.usb-0d8c_USB_Sound_Device-00.iec958-stereo/name",
                            "Desk, left" },
                        { "alsa_output.pci-0000_00_1f.3.analog-stereo/icon",
                            "/usr/share/icons/x y/audio.png" } } } },
            { "future", { { }, { { "kept", "as is" } } } },
        };
        changed.exportOnSave = true;
        QTest::newRow("changed") << changed;
        Config empty;
        empty.widgets.clear();
        QTest::newRow("no widgets") << empty;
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
        QTest::newRow("pop-out position") << QByteArray("[popout]\nmedia=12\n");
        QTest::newRow("format") << QByteArray("[panel]\nformat=new\n");
    }

    void badValuesAreRejected()
    {
        QFETCH(QByteArray, text);
        QTest::ignoreMessage(QtWarningMsg, QRegularExpression("bad (panel|popout)/"));
        QVERIFY(!loadText(text));
    }

    void itemGroupsAreKeptAsTheFileHasThem()
    {
        const std::optional<Config> loaded
            = loadText("[panel]\nwidgets=clock\n"
                       "[exports]\nonsave=true\n"
                       "[clock]\nformats=HH:mm, hh:mm AP\ntime=old\n"
                       "[sound]\na\\icon=\na\\name=Phones\niconSize=big\n");
        QVERIFY(loaded);
        QCOMPARE(loaded->items.size(), 2u);
        QCOMPARE(loaded->settings("clock").value("formats"),
            QVariant(QStringList { "HH:mm", "hh:mm AP" }));
        QCOMPARE(loaded->settings("clock").value("time"), QVariant("old"));
        QCOMPARE(loaded->settings("sound").value("a/icon"), QVariant(""));
        QCOMPARE(loaded->settings("sound").value("a/name"), QVariant("Phones"));
        QCOMPARE(loaded->settings("sound").value("iconSize"), QVariant("big"));
        QVERIFY(loaded->settings("tasks").isEmpty());
    }

    void savedItemGroupsReplaceTheFiles()
    {
        const QTemporaryDir dir;
        const QString path = dir.filePath("config.ini");
        QVERIFY(writeText(path, "[clock]\ntime=HH:mm\nformats=HH:mm\n[tasks]\ntile=60\n"));
        std::optional<Config> config = loadConfig(path);
        QVERIFY(config);
        config->setSettings("clock", { { "formats", "hh:mm AP" } });
        config->setSettings("tasks", { });
        QVERIFY(saveConfig(*config, path));
        QFile file(path);
        QVERIFY(file.open(QIODevice::ReadOnly));
        const QByteArray text = file.readAll();
        QVERIFY(text.contains("formats=hh:mm AP"));
        QVERIFY(!text.contains("time="));
        QVERIFY(!text.contains("[tasks]"));
        QVERIFY(!text.contains("tile"));
    }

    void aTypeAppliesWhereTheConfigNamesOne()
    {
        Config config;
        config.items["second"] = { "clock", { } };
        QCOMPARE(config.typeOf("second"), QString("clock"));
        QCOMPARE(config.typeOf("tasks"), QString("tasks"));
        config.setSettings("second", { });
        QVERIFY(config.items.contains("second"));
        config.setSettings("tasks", { { "tile", "60" } });
        config.setSettings("tasks", { });
        QVERIFY(!config.items.contains("tasks"));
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
