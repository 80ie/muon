#include "panel/configtoml.h"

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

QByteArray readText(const QString& path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

std::optional<Config> loadText(const QByteArray& text)
{
    const QTemporaryDir dir;
    const QString path = dir.filePath("config.toml");
    return writeText(path, text) ? loadConfig(path) : std::nullopt;
}

QRegularExpression badKey(const QString& key)
{
    return QRegularExpression("config\\.toml: bad " + QRegularExpression::escape(key) + "$");
}

// `widgets` on the shelf, and each group's items by its key.
Config onShelf(const QStringList& widgets, const std::map<QString, QStringList>& groups)
{
    Config config;
    config.widgets = widgets;
    for (const auto& [key, items] : groups) {
        config.setType(key, "group");
        config.items[key].items = items;
    }
    return config;
}

} // namespace

class ConfigTomlTest : public QObject {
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
        changed.widgets = QStringList { "tasks", "clock", "music", "clock2", "a.b c" };
        changed.poppedOut = QStringList { "music", "media", "sound" };
        changed.windowPositions = { { "media", QPoint(1220, 300) }, { "clock", QPoint(-4, 0) },
            { "gone", QPoint(8, 9) } };
        changed.items = {
            { "clock",
                { { }, { },
                    { { "formats",
                        QStringList { "HH:mm:ss", "MM.dd.yyyy\ndddd", "dddd, MMM d" } } } } },
            { "clock2", { "clock", "Berlin \"city\" é", { } } },
            { "named", { { }, "Desk", { } } },
            { "a.b c", { "clock", { }, { { "formats", QStringList { "HH:mm" } } } } },
            { "tasks", { { }, { }, { { "tile", qlonglong(60) }, { "floor", qlonglong(40) } } } },
            { "media",
                { { }, { },
                    { { "title", "%artist% - %title%" }, { "subtitle", "" }, { "trackbar", true },
                        { "ratio", 1.5 }, { "whole", 2.0 }, { "none", QStringList() },
                        { "one", QStringList { "a" } } } } },
            { "sound",
                { { }, { },
                    { { "iconSize", qlonglong(32) },
                        { "alsa_output.usb-0d8c_USB_Sound_Device-00.iec958-stereo/name",
                            "Desk, left" },
                        { "alsa_output.pci-0000_00_1f.3.analog-stereo/icon",
                            "/usr/share/icons/x y/audio.png" } } } },
            { "future", { "separator", { }, { { "kept", "as is" } } } },
        };
        changed.items["clock"].padding = 4;
        changed.items["tasks"].titlebar = true;
        changed.items["tasks"].collapsed = true;
        changed.items["music"] = { "group", "Music", { } };
        changed.items["music"].items = { "media", "group" };
        changed.items["group"].items = { "sound" };
        changed.exportOnSave = true;
        changed.font = { "Fixed", "Bold", paint::FontQuality::Smooth, 12 };
        QTest::newRow("changed") << changed;
        Config empty;
        empty.widgets.clear();
        QTest::newRow("no items") << empty;
    }

    void roundTrip()
    {
        QFETCH(Config, config);
        const QTemporaryDir dir;
        const QString path = dir.filePath("config.toml");
        QTest::failOnWarning();
        QVERIFY(saveConfig(config, path));
        const std::optional<Config> loaded = loadConfig(path);
        QVERIFY(loaded);
        QVERIFY(*loaded == config);
    }

    void anItemWithOnlySettingsGetsNoTableOfItsOwn()
    {
        Config config;
        config.windowPositions = { { "media", QPoint(1, 2) } };
        config.items = { { "clock", { { }, { }, { { "formats", QStringList { "HH:mm" } } } } },
            { "tasks", { "tasks", { }, { } } }, { "empty", { { }, { }, { } } } };
        const QTemporaryDir dir;
        const QString path = dir.filePath("config.toml");
        QVERIFY(saveConfig(config, path));
        const QByteArray text = readText(path);
        QVERIFY(text.contains("[items.clock.settings]"));
        QVERIFY(!text.contains("[items.clock]"));
        QVERIFY(text.contains("[items.media]"));
        QVERIFY(!text.contains("tasks]"));
        QVERIFY(!text.contains("empty"));
    }

    void aNameIsKeptOnlyWhereSet()
    {
        Config config;
        config.setName("clock", "Berlin");
        config.setName("tasks", "");
        QCOMPARE(config.name("clock"), QString("Berlin"));
        QCOMPARE(config.name("tasks"), QString());
        QCOMPARE(config.items.size(), 1u);
        const QTemporaryDir dir;
        const QString path = dir.filePath("config.toml");
        QVERIFY(saveConfig(config, path));
        QVERIFY(readText(path).contains("[items.clock]\nname = \"Berlin\""));
        config.setName("clock", "");
        QVERIFY(config.items.empty());
        QVERIFY(saveConfig(config, path));
        QVERIFY(!readText(path).contains("name"));
    }

    void paddingIsKeptOnlyWhereSet()
    {
        Config config;
        config.setPadding("media", 6);
        QCOMPARE(config.padding("media"), 6);
        const QTemporaryDir dir;
        const QString path = dir.filePath("config.toml");
        QVERIFY(saveConfig(config, path));
        QVERIFY(readText(path).contains("[items.media]\npadding = 6"));
        config.setPadding("media", 0);
        QVERIFY(config.items.empty());
        QVERIFY(saveConfig(config, path));
        QVERIFY(!readText(path).contains("padding"));
    }

    void titlebarAndCollapsedAreKeptOnlyWhereSet()
    {
        Config config;
        config.setTitlebar("media", true);
        config.setCollapsed("media", true);
        QVERIFY(config.titlebar("media"));
        QVERIFY(config.collapsed("media"));
        const QTemporaryDir dir;
        const QString path = dir.filePath("config.toml");
        QVERIFY(saveConfig(config, path));
        QVERIFY(readText(path).contains("[items.media]\ncollapsed = true\ntitlebar = true"));
        config.setTitlebar("media", false);
        config.setCollapsed("media", false);
        QVERIFY(config.items.empty());
        QVERIFY(saveConfig(config, path));
        const QString text = readText(path);
        QVERIFY(!text.contains("titlebar") && !text.contains("collapsed"));
    }

    void aGroupsTitlebarIsWrittenOnlyWhenOff()
    {
        Config config;
        config.widgets = { "group" };
        config.setGroupItems("group", { "clock" });
        const QTemporaryDir dir;
        const QString path = dir.filePath("config.toml");
        QVERIFY(saveConfig(config, path));
        QVERIFY(!readText(path).contains("titlebar"));
        config.setTitlebar("group", false);
        QVERIFY(saveConfig(config, path));
        QVERIFY(readText(path).contains("titlebar = false"));
        const std::optional<Config> loaded = loadConfig(path);
        QVERIFY(loaded);
        QVERIFY(*loaded == config);
        QVERIFY(!loaded->titlebar("group"));
    }

    void aTitlebarLikeTheTypesIsReadAsNone()
    {
        QTest::failOnWarning();
        const std::optional<Config> loaded
            = loadText("[shelf]\nitems = [\"group\", \"clock\"]\n"
                       "[items.group]\ntitlebar = true\nitems = [\"media\"]\n"
                       "[items.clock]\ntitlebar = false\n");
        QVERIFY(loaded);
        QVERIFY(*loaded == onShelf({ "group", "clock" }, { { "group", { "media" } } }));
    }

    void aGroupOffTheShelfHoldsNothing()
    {
        QTest::failOnWarning();
        const std::optional<Config> loaded
            = loadText("[shelf]\nitems = [\"clock\"]\n"
                       "[items.group]\nitems = [\"media\"]\n"
                       "[items.off]\ntype = \"group\"\nitems = [\"clock\"]\n");
        QVERIFY(loaded);
        Config expected = onShelf({ "clock" }, { });
        expected.setType("off", "group");
        QVERIFY(*loaded == expected);
    }

    void aFileThatCannotBeWrittenWarns()
    {
        const QTemporaryDir dir;
        QTest::ignoreMessage(
            QtWarningMsg, QRegularExpression("no-such-dir/config\\.toml: cannot write$"));
        QVERIFY(!saveConfig(Config(), dir.filePath("no-such-dir/config.toml")));
    }

    void missingKeysKeepDefaults_data()
    {
        QTest::addColumn<QByteArray>("text");
        QTest::addColumn<Config>("expected");
        QTest::newRow("empty") << QByteArray() << Config();
        Config left;
        left.side = Qt::LeftEdge;
        QTest::newRow("edge") << QByteArray("[shelf]\nedge = \"left\"\n") << left;
        Config roomy;
        roomy.spacing = 10;
        QTest::newRow("spacing") << QByteArray("[shelf]\nspacing = 10\n") << roomy;
        Config bigger;
        bigger.font.points = 10;
        QTest::newRow("workspace") << QByteArray("[workspace]\npoints = 10\n") << bigger;
        Config unknown;
        unknown.exportOnSave = true;
        QTest::newRow("unknown keys") << QByteArray("[exports]\nonsave = true\nmore = 1\n"
                                                    "[future]\nx = 1\n[shelf]\ncolor = 3\n")
                                      << unknown;
    }

    void missingKeysKeepDefaults()
    {
        QFETCH(QByteArray, text);
        QFETCH(Config, expected);
        QTest::failOnWarning();
        const std::optional<Config> loaded = loadText(text);
        QVERIFY(loaded);
        QVERIFY(*loaded == expected);
    }

    void aBadValueTakesItsDefault_data()
    {
        QTest::addColumn<QByteArray>("text");
        QTest::addColumn<QString>("key");
        QTest::addColumn<Config>("expected");
        Config wide;
        wide.width = 200;
        const auto shelf
            = [&](const char* line) { return QByteArray("[shelf]\n") + line + "\nwidth = 200\n"; };
        QTest::newRow("edge") << shelf("edge = \"top\"") << "shelf.edge" << wide;
        QTest::newRow("edge kind") << shelf("edge = 1") << "shelf.edge" << wide;
        QTest::newRow("width") << QByteArray("[shelf]\nwidth = \"wide\"\n") << "shelf.width"
                               << Config();
        QTest::newRow("width real")
            << QByteArray("[shelf]\nwidth = 1.5\n") << "shelf.width" << Config();
        QTest::newRow("spacing") << shelf("spacing = \"wide\"") << "shelf.spacing" << wide;
        QTest::newRow("negative spacing") << shelf("spacing = -1") << "shelf.spacing" << wide;
        QTest::newRow("large spacing") << shelf("spacing = 21") << "shelf.spacing" << wide;
        QTest::newRow("scale") << shelf("scale = 1.5") << "shelf.scale" << wide;
        QTest::newRow("no scale") << shelf("scale = 0") << "shelf.scale" << wide;
        QTest::newRow("large scale") << shelf("scale = 5") << "shelf.scale" << wide;
        QTest::newRow("items") << shelf("items = \"clock\"") << "shelf.items" << wide;
        QTest::newRow("item kinds") << shelf("items = [\"clock\", 1]") << "shelf.items" << wide;
        QTest::newRow("shelf") << QByteArray("shelf = 3\n") << "shelf" << Config();
        QTest::newRow("items table") << QByteArray("items = 3\n") << "items" << Config();
        QTest::newRow("item") << QByteArray("[items]\nclock = 3\n") << "items.clock" << Config();
        QTest::newRow("type") << QByteArray("[items.clock]\ntype = 3\n") << "items.clock.type"
                              << Config();
        QTest::newRow("name") << QByteArray("[items.clock]\nname = 3\n") << "items.clock.name"
                              << Config();
        QTest::newRow("padding") << QByteArray("[items.clock]\npadding = \"wide\"\n")
                                 << "items.clock.padding" << Config();
        QTest::newRow("negative padding")
            << QByteArray("[items.clock]\npadding = -1\n") << "items.clock.padding" << Config();
        QTest::newRow("large padding")
            << QByteArray("[items.clock]\npadding = 21\n") << "items.clock.padding" << Config();
        QTest::newRow("titlebar") << QByteArray("[items.clock]\ntitlebar = 1\n")
                                  << "items.clock.titlebar" << Config();
        QTest::newRow("collapsed") << QByteArray("[items.clock]\ncollapsed = \"yes\"\n")
                                   << "items.clock.collapsed" << Config();
        QTest::newRow("window") << QByteArray("[items.clock]\nwindow = \"yes\"\n")
                                << "items.clock.window" << Config();
        QTest::newRow("position") << QByteArray("[items.clock]\nposition = [1]\n")
                                  << "items.clock.position" << Config();
        QTest::newRow("position kind") << QByteArray("[items.clock]\nposition = [1, \"a\"]\n")
                                       << "items.clock.position" << Config();
        QTest::newRow("settings") << QByteArray("[items.clock]\nsettings = 3\n")
                                  << "items.clock.settings" << Config();
        QTest::newRow("group items")
            << QByteArray("[items.group]\nitems = 3\n") << "items.group.items" << Config();
        QTest::newRow("group item kinds") << QByteArray("[items.group]\nitems = [\"clock\", 1]\n")
                                          << "items.group.items" << Config();
        QTest::newRow("onsave") << QByteArray("[exports]\nonsave = \"yes\"\n") << "exports.onsave"
                                << Config();
        QTest::newRow("exports") << QByteArray("exports = 1\n") << "exports" << Config();
        QTest::newRow("workspace") << QByteArray("workspace = 1\n") << "workspace" << Config();
    }

    void aBadPartOfTheWorkspacesFontTakesItsDefault()
    {
        QTest::failOnWarning();
        QTest::ignoreMessage(QtWarningMsg, "workspace/quality: bad value");
        const std::optional<Config> loaded
            = loadText("[workspace]\nfont = \"Fixed\"\nquality = \"crisp\"\n");
        QVERIFY(loaded);
        Config expected;
        expected.font.family = "Fixed";
        QVERIFY(*loaded == expected);
    }

    void aBadValueTakesItsDefault()
    {
        QFETCH(QByteArray, text);
        QFETCH(QString, key);
        QFETCH(Config, expected);
        QTest::failOnWarning();
        QTest::ignoreMessage(QtWarningMsg, badKey(key));
        const std::optional<Config> loaded = loadText(text);
        QVERIFY(loaded);
        QVERIFY(*loaded == expected);
    }

    void aFileThatDoesNotParseGivesNone()
    {
        QTest::ignoreMessage(QtWarningMsg, QRegularExpression("config\\.toml: .+ \\(line 2\\)$"));
        QVERIFY(!loadText("[shelf]\nwidth = \n"));
    }

    void aMissingFileGivesNone()
    {
        QTest::ignoreMessage(QtWarningMsg, QRegularExpression("no-such\\.toml: cannot read$"));
        QVERIFY(!loadConfig("/no-such.toml"));
    }

    void settingsKeepTheirKinds()
    {
        const std::optional<Config> loaded = loadText("[items.media.settings]\n"
                                                      "title = \"%title%\"\n"
                                                      "height = 28\n"
                                                      "ratio = 1.5\n"
                                                      "on = true\n"
                                                      "list = [\"a\", \"b\"]\n"
                                                      "one = [\"a\"]\n"
                                                      "none = []\n"
                                                      "\"a.b/c\" = \"flat\"\n");
        QVERIFY(loaded);
        const QVariantMap expected { { "title", "%title%" }, { "height", qlonglong(28) },
            { "ratio", 1.5 }, { "on", true }, { "list", QStringList { "a", "b" } },
            { "one", QStringList { "a" } }, { "none", QStringList() }, { "a.b/c", "flat" } };
        QCOMPARE(loaded->settings("media"), expected);
        QCOMPARE(
            loaded->settings("media").value("height").metaType(), QMetaType::fromType<qlonglong>());
    }

    void settingsOfAnotherKindAreSkipped()
    {
        QTest::failOnWarning();
        for (const char* name : { "mixed", "nested", "when" })
            QTest::ignoreMessage(QtWarningMsg, badKey(QString("items.media.settings.") + name));
        const std::optional<Config> loaded = loadText("[items.media.settings]\n"
                                                      "ok = 1\n"
                                                      "mixed = [\"a\", 1]\n"
                                                      "nested = { a = 1 }\n"
                                                      "when = 2026-11-25\n");
        QVERIFY(loaded);
        QCOMPARE(loaded->settings("media"), (QVariantMap { { "ok", qlonglong(1) } }));
    }

    void itemsAreKeyedApartFromTheirType()
    {
        const std::optional<Config> loaded
            = loadText("[items.clock2]\ntype = \"clock\"\n"
                       "[items.clock]\ntype = \"clock\"\nposition = [3, 4]\n"
                       "[items.tasks]\nwindow = false\n");
        QVERIFY(loaded);
        QCOMPARE(loaded->items.size(), 1u);
        QCOMPARE(loaded->typeOf("clock2"), QString("clock"));
        QCOMPARE(loaded->typeOf("clock"), QString("clock"));
        QVERIFY(loaded->items.at("clock2").type == "clock");
        QVERIFY(loaded->items.at("clock2").settings.isEmpty());
        QCOMPARE(
            loaded->windowPositions, (std::map<QString, QPoint> { { "clock", QPoint(3, 4) } }));
    }

    void anItemInAWindowIsOnlyPoppedOutIfOnTheShelf()
    {
        const std::optional<Config> loaded
            = loadText("[shelf]\nitems = [\"media\", \"\", \"clock\", \"tray\"]\n"
                       "[items.tray]\nwindow = true\n"
                       "[items.media]\nwindow = true\n"
                       "[items.off]\nwindow = true\n"
                       "[items.clock]\nwindow = false\n");
        QVERIFY(loaded);
        QCOMPARE(loaded->widgets, (QStringList { "media", "clock", "tray" }));
        QCOMPARE(loaded->poppedOut, (QStringList { "media", "tray" }));
    }

    void anItemInAGroupPopsOutInTheShelfsOrder()
    {
        const std::optional<Config> loaded
            = loadText("[shelf]\nitems = [\"clock\", \"group\", \"tray\"]\n"
                       "[items.group]\nitems = [\"media\"]\nwindow = true\n"
                       "[items.media]\nwindow = true\n"
                       "[items.tray]\nwindow = true\n"
                       "[items.off]\ntype = \"group\"\nitems = [\"sound\"]\n"
                       "[items.sound]\nwindow = true\n");
        QVERIFY(loaded);
        QCOMPARE(loaded->poppedOut, (QStringList { "group", "media", "tray" }));
    }

    void onlyAGroupHoldsItems()
    {
        QTest::failOnWarning();
        const std::optional<Config> loaded
            = loadText("[shelf]\nitems = [\"clock\"]\n[items.clock]\nitems = [\"tasks\"]\n");
        QVERIFY(loaded);
        QVERIFY(*loaded == onShelf({ "clock" }, { }));
    }

    void anItemPlacedTwiceKeepsItsFirstPlace_data()
    {
        QTest::addColumn<QByteArray>("text");
        QTest::addColumn<QString>("warning");
        QTest::addColumn<Config>("expected");
        QTest::newRow("on the shelf")
            << QByteArray("[shelf]\nitems = [\"clock\", \"media\", \"clock\"]\n")
            << "clock placed twice, dropped from shelf.items" << onShelf({ "clock", "media" }, { });
        QTest::newRow("in a group first")
            << QByteArray("[shelf]\nitems = [\"group\", \"media\"]\n"
                          "[items.group]\nitems = [\"media\", \"sound\"]\n")
            << "media placed twice, dropped from shelf.items"
            << onShelf({ "group" }, { { "group", { "media", "sound" } } });
        QTest::newRow("in two groups")
            << QByteArray("[shelf]\nitems = [\"group\", \"group2\"]\n"
                          "[items.group]\nitems = [\"clock\"]\n"
                          "[items.group2]\ntype = \"group\"\nitems = [\"clock\", \"tasks\"]\n")
            << "clock placed twice, dropped from items.group2.items"
            << onShelf(
                   { "group", "group2" }, { { "group", { "clock" } }, { "group2", { "tasks" } } });
        QTest::newRow("in itself") << QByteArray("[shelf]\nitems = [\"group\"]\n"
                                                 "[items.group]\nitems = [\"group\", \"clock\"]\n")
                                   << "group placed twice, dropped from items.group.items"
                                   << onShelf({ "group" }, { { "group", { "clock" } } });
        QTest::newRow("only itself")
            << QByteArray("[shelf]\nitems = [\"group\"]\n[items.group]\nitems = [\"group\"]\n")
            << "group placed twice, dropped from items.group.items" << onShelf({ "group" }, { });
        QTest::newRow("in itself through another")
            << QByteArray("[shelf]\nitems = [\"group\"]\n"
                          "[items.group]\nitems = [\"group2\"]\n"
                          "[items.group2]\ntype = \"group\"\nitems = [\"group\"]\n")
            << "group placed twice, dropped from items.group2.items"
            << onShelf({ "group" }, { { "group", { "group2" } }, { "group2", { } } });
    }

    void anItemPlacedTwiceKeepsItsFirstPlace()
    {
        QFETCH(QByteArray, text);
        QFETCH(QString, warning);
        QFETCH(Config, expected);
        QTest::failOnWarning();
        QTest::ignoreMessage(QtWarningMsg,
            QRegularExpression("config\\.toml: " + QRegularExpression::escape(warning) + "$"));
        const std::optional<Config> loaded = loadText(text);
        QVERIFY(loaded);
        QVERIFY(*loaded == expected);
    }

    void theShelfItemsAreNotAddedTo()
    {
        const std::optional<Config> loaded = loadText("[shelf]\nitems = [\"clock\", \"media\"]\n");
        QVERIFY(loaded);
        QCOMPARE(loaded->widgets, (QStringList { "clock", "media" }));
    }
};

QTEST_GUILESS_MAIN(ConfigTomlTest)
#include "configtoml_test.moc"
