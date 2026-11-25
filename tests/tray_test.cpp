#include "widgets/tray.h"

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
