#include "widgets/trayslot.h"
#include "x11/tray.h"

#include <QTest>

#include <vector>

namespace {

QString value(const QStringList& arguments, const char* option)
{
    const qsizetype at = arguments.indexOf(QLatin1StringView(option));
    return at < 0 ? QString() : arguments.value(at + 1);
}

} // namespace

class TrayTest : public QObject {
    Q_OBJECT

private slots:
    void arguments()
    {
        const QStringList arguments = trayArguments(4, 1);
        QCOMPARE(value(arguments, "--config"), "/dev/null");
        QVERIFY(arguments.contains("--parent-bg"));
        QVERIFY(!arguments.contains("--background"));
        QCOMPARE(value(arguments, "--geometry"), "4x1");
        QCOMPARE(value(arguments, "--max-geometry"), "4x0");
        QCOMPARE(value(arguments, "--icon-size"), "22");
        QCOMPARE(value(arguments, "--slot-size"), "26");
    }

    // Columns are slots, the same at any scale; sizes are the screen's pixels.
    void scaledArguments()
    {
        const QStringList arguments = trayArguments(4, 2);
        QCOMPARE(value(arguments, "--geometry"), "4x1");
        QCOMPARE(value(arguments, "--icon-size"), "44");
        QCOMPARE(value(arguments, "--slot-size"), "52");
    }

    void columns_data()
    {
        QTest::addColumn<int>("width");
        QTest::addColumn<int>("columns");
        QTest::newRow("panel default") << 153 << 5;
        QTest::newRow("exactly three") << 90 << 3;
        QTest::newRow("a pixel short of three") << 89 << 2;
        QTest::newRow("narrower than an icon") << 20 << 1;
    }

    void columns()
    {
        QFETCH(int, width);
        QFETCH(int, columns);
        QCOMPARE(trayColumns(width), columns);
    }

    void height_data()
    {
        QTest::addColumn<int>("width");
        QTest::addColumn<int>("icons");
        QTest::addColumn<int>("height");
        QTest::newRow("empty") << 153 << 0 << 26;
        QTest::newRow("one full row") << 153 << 5 << 26;
        QTest::newRow("one over") << 153 << 6 << 52;
        QTest::newRow("one column") << 20 << 3 << 78;
    }

    void height()
    {
        QFETCH(int, width);
        QFETCH(int, icons);
        QFETCH(int, height);
        QCOMPARE(trayHeight(width, icons), height);
    }

    void muonTray_data()
    {
        const auto command = [](const QString& program, const QStringList& arguments) {
            return QStringList { program } + arguments;
        };
        QStringList otherRows = trayArguments(3, 1);
        otherRows[otherRows.indexOf("--geometry") + 1] = "3x2";
        QStringList another = trayArguments(3, 1);
        another.removeAt(another.indexOf("--config"));
        another.removeAt(another.indexOf("/dev/null"));

        QTest::addColumn<QStringList>("commandLine");
        QTest::addColumn<bool>("muons");
        QTest::newRow("six columns") << command("stalonetray", trayArguments(6, 1)) << true;
        QTest::newRow("three columns") << command("stalonetray", trayArguments(3, 1)) << true;
        QTest::newRow("scaled") << command("stalonetray", trayArguments(5, 2)) << true;
        QTest::newRow("by path") << command("/usr/bin/stalonetray", trayArguments(6, 1)) << true;
        QTest::newRow("another program") << command("xclock", trayArguments(6, 1)) << false;
        QTest::newRow("no arguments") << QStringList { "stalonetray" } << false;
        QTest::newRow("its own geometry")
            << command("stalonetray", { "--config", "/dev/null", "--geometry", "2x1" }) << false;
        QTest::newRow("an rc file") << command("stalonetray", another) << false;
        QTest::newRow("more rows") << command("stalonetray", otherRows) << false;
        QTest::newRow("one more argument")
            << command("stalonetray", trayArguments(6, 1) + QStringList { "--sticky" }) << false;
        QTest::newRow("none") << QStringList { } << false;
    }

    void muonTray()
    {
        QFETCH(QStringList, commandLine);
        QFETCH(bool, muons);
        QCOMPARE(isMuonTray(commandLine), muons);
    }

    void icons()
    {
        const std::vector<QRect> children { QRect(2, 28, 22, 22), QRect(28, 2, 22, 22),
            QRect(2, 2, 22, 22), QRect(-1, -1, 1, 1), QRect(0, 0, 1, 1) };
        QCOMPARE(countIcons(children), 3);
        QCOMPARE(countIcons({ }), 0);
    }
};

QTEST_GUILESS_MAIN(TrayTest)
#include "tray_test.moc"
