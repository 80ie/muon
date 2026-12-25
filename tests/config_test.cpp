#include "panel/config.h"

#include <QTest>

class ConfigTest : public QObject {
    Q_OBJECT

private slots:
    void aTypeIsKeptOnlyWhereItDiffersFromTheKey()
    {
        Config config;
        config.setType("clock2", "clock");
        config.setType("tasks", "tasks");
        QCOMPARE(config.typeOf("clock2"), QString("clock"));
        QCOMPARE(config.typeOf("tasks"), QString("tasks"));
        QCOMPARE(config.items.size(), 1u);
        config.setType("clock2", "clock2");
        QVERIFY(config.items.empty());
    }

    void aNewKeyIsTheTypesOwnThenNumbered()
    {
        Config config;
        QCOMPARE(config.newKey("clock", { }), QString("clock"));
        QCOMPARE(config.newKey("clock", { "clock" }), QString("clock2"));
        QCOMPARE(config.newKey("clock", { "clock", "clock3" }), QString("clock2"));
        QCOMPARE(config.newKey("clock", { "clock", "clock2", "tasks" }), QString("clock3"));
    }

    void aNewKeyTakesBackAnItemOfTheSameType()
    {
        Config config;
        config.setType("clock2", "clock");
        config.setSettings("clock2", { { "formats", QStringList { "HH:mm" } } });
        QCOMPARE(config.newKey("clock", { "clock" }), QString("clock2"));
        QCOMPARE(config.newKey("tasks", { "clock" }), QString("tasks"));
    }

    void aNewKeySkipsOneThatBelongsToAnotherType()
    {
        Config config;
        config.setType("clock", "tasks");
        config.setType("clock2", "tasks");
        config.setSettings("clock3", { { "kept", "as is" } });
        QCOMPARE(config.newKey("clock", { }), QString("clock4"));
    }

    void aTitlebarIsKeptOnlyWhereItDiffersFromTheTypes()
    {
        Config config;
        config.setType("music", "group");
        QVERIFY(config.titlebar("group"));
        QVERIFY(config.titlebar("music"));
        QVERIFY(!config.titlebar("clock"));
        config.setTitlebar("music", false);
        config.setTitlebar("clock", true);
        QVERIFY(!config.titlebar("music"));
        QVERIFY(config.titlebar("clock"));
        QCOMPARE(config.items.at("music").titlebar, std::optional(false));
        QCOMPARE(config.items.at("clock").titlebar, std::optional(true));
        config.setTitlebar("group", true);
        config.setTitlebar("music", true);
        config.setTitlebar("clock", false);
        QVERIFY(config.items.at("music").titlebar == std::nullopt);
        QCOMPARE(config.items.size(), 1u);
    }

    void aGroupWithNoItemsKeepsNoList()
    {
        Config config;
        config.setGroupItems("group", { "clock", "media" });
        QCOMPARE(config.groupItems("group"), (QStringList { "clock", "media" }));
        QVERIFY(config.groupItems("clock").isEmpty());
        config.setGroupItems("group", { });
        QVERIFY(config.items.empty());
    }

    void groupsNotGivenHoldNothing()
    {
        Config config;
        config.setType("music", "group");
        config.setGroupItems("music", { "media" });
        config.setGroupItems("group", { "clock" });
        config.setGroupItems("group2", { "tasks" });
        config.setGroups({ { "group2", { "tasks", "tray" } }, { "group3", { "sound" } } });
        QVERIFY(config.groupItems("music").isEmpty());
        QCOMPARE(config.typeOf("music"), QString("group"));
        QVERIFY(!config.items.contains("group"));
        QCOMPARE(config.groupItems("group2"), (QStringList { "tasks", "tray" }));
        QCOMPARE(config.groupItems("group3"), QStringList { "sound" });
    }

    void aShelfKeepsAThicknessForEachWayItLies()
    {
        ShelfConfig shelf;
        shelf.setThickness(Qt::LeftEdge, 200);
        shelf.setThickness(Qt::BottomEdge, 58);
        QCOMPARE(shelf.thickness(Qt::RightEdge), 200);
        QCOMPARE(shelf.thickness(Qt::TopEdge), 58);
    }

    void placedRunsOverShelvesAndGroups()
    {
        Config config;
        config.shelves = { { Qt::LeftEdge, { .items = { "group", "clock" } } },
            { Qt::BottomEdge, { .items = { "tray" } } } };
        config.setGroupItems("group", { "media", "group2" });
        config.setType("group2", "group");
        config.setGroupItems("group2", { "sound" });
        QCOMPARE(config.placed(),
            (QStringList { "group", "media", "group2", "sound", "clock", "tray" }));
    }
};

QTEST_GUILESS_MAIN(ConfigTest)
#include "config_test.moc"
