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
};

QTEST_GUILESS_MAIN(ConfigTest)
#include "config_test.moc"
