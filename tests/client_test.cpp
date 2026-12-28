#include "windows/client.h"

#include <QTest>

#include <vector>

using namespace Qt::StringLiterals;

namespace {

const QRect screen(0, 0, 1600, 900);

Client at(const QRect& geometry, quint32 desktop = 0)
{
    Client client;
    client.geometry = geometry;
    client.desktop = desktop;
    return client;
}

// A _NET_WM_ICON image of `size` square, every pixel `pixel`.
void appendIcon(std::vector<quint32>& value, quint32 size, quint32 pixel)
{
    value.push_back(size);
    value.push_back(size);
    value.insert(value.end(), size * size, pixel);
}

} // namespace

class ClientTest : public QObject {
    Q_OBJECT

private slots:
    void isShown_data()
    {
        QTest::addColumn<Client>("client");
        QTest::addColumn<bool>("shown");
        QTest::newRow("on the screen") << at({ 100, 100, 300, 200 }) << true;
        QTest::newRow("on the next page") << at({ 1700, 100, 300, 200 }) << false;
        QTest::newRow("on the page above") << at({ 100, -800, 300, 200 }) << false;
        QTest::newRow("across the edge") << at({ 1500, 100, 300, 200 }) << true;
        QTest::newRow("against the edge") << at({ 1600, 100, 300, 200 }) << false;
        QTest::newRow("on another desktop") << at({ 100, 100, 300, 200 }, 1) << false;
        QTest::newRow("on every desktop") << at({ 100, 100, 300, 200 }, allDesktops) << true;
        Client skipped = at({ 100, 100, 300, 200 });
        skipped.skipTaskbar = true;
        QTest::newRow("skipping the taskbar") << skipped << false;
    }

    void isShown()
    {
        QFETCH(Client, client);
        QFETCH(bool, shown);
        QCOMPARE(::isShown(client, screen, 0), shown);
    }

    void isOnTopLooksAtTheShownAlone()
    {
        std::vector<Client> shown(2);
        shown[0].window = 1;
        shown[1].window = 2;
        const std::vector<quint32> stacking { 1, 2, 9 };
        QVERIFY(isOnTop(2, shown, stacking));
        QVERIFY(!isOnTop(1, shown, stacking));
        QVERIFY(!isOnTop(9, shown, stacking));
        QVERIFY(!isOnTop(1, shown, { }));
    }

    void aMinimizedWindowIsNotOnTop()
    {
        std::vector<Client> shown(2);
        shown[0].window = 1;
        shown[1].window = 2;
        shown[1].minimized = true;
        QVERIFY(isOnTop(1, shown, std::vector<quint32> { 1, 2 }));
    }

    void decodeIconsKeepsEverySize()
    {
        std::vector<quint32> value;
        for (quint32 size : { 48, 16, 32 })
            appendIcon(value, size, 0xff000000 | size);
        const std::vector<QImage> icons = decodeIcons(value);
        QCOMPARE(icons.size(), std::size_t(3));
        QCOMPARE(icons[1].size(), QSize(16, 16));
        QCOMPARE(icons[1].pixel(0, 0), 0xff000010u);
    }

    void decodeIconsKeepsAlpha()
    {
        std::vector<quint32> value { 2, 1, 0x80ff0000, 0x00000000 };
        const std::vector<QImage> icons = decodeIcons(value);
        QCOMPARE(icons.size(), std::size_t(1));
        QCOMPARE(icons[0].size(), QSize(2, 1));
        QCOMPARE(icons[0].pixel(0, 0), 0x80ff0000u);
        QCOMPARE(qAlpha(icons[0].pixel(1, 0)), 0);
    }

    void decodeIconsStopsAtBadData()
    {
        QVERIFY(decodeIcons({ }).empty());
        QVERIFY(decodeIcons(std::vector<quint32> { 4, 4, 1, 2, 3 }).empty());
        QVERIFY(decodeIcons(std::vector<quint32> { 0, 4 }).empty());
        std::vector<quint32> value;
        appendIcon(value, 16, 1);
        value.insert(value.end(), { 32, 32, 7 });
        const std::vector<QImage> icons = decodeIcons(value);
        QCOMPARE(icons.size(), std::size_t(1));
        QCOMPARE(icons[0].width(), 16);
    }

    void iconForTakesTheLargestThatFits_data()
    {
        QTest::addColumn<QSize>("box");
        QTest::addColumn<int>("width");
        QTest::newRow("exact") << QSize(32, 32) << 32;
        QTest::newRow("between") << QSize(40, 40) << 32;
        QTest::newRow("too short") << QSize(48, 20) << 16;
        QTest::newRow("none fits") << QSize(8, 8) << 16;
        QTest::newRow("all fit") << QSize(100, 100) << 48;
    }

    void iconForTakesTheLargestThatFits()
    {
        QFETCH(QSize, box);
        QFETCH(int, width);
        std::vector<QImage> icons;
        for (int size : { 48, 16, 32 })
            icons.emplace_back(size, size, QImage::Format_ARGB32);
        QCOMPARE(iconFor(icons, box).width(), width);
        QVERIFY(iconFor({ }, box).isNull());
    }

    void choosesThemeIcon_data()
    {
        QTest::addColumn<QList<int>>("own");
        QTest::addColumn<QString>("theme");
        QTest::addColumn<bool>("always");
        QTest::addColumn<bool>("prefers");
        const QString theme = u"spotify-client"_s;
        QTest::newRow("16 in 24 slot") << QList<int> { 16 } << theme << false << true;
        QTest::newRow("none own") << QList<int> { } << theme << false << true;
        QTest::newRow("fills the slot") << QList<int> { 16, 24 } << theme << false << false;
        QTest::newRow("bigger than the slot") << QList<int> { 48 } << theme << false << false;
        QTest::newRow("fills the height only") << QList<int> { 18 } << theme << false << false;
        QTest::newRow("no theme icon") << QList<int> { 16 } << QString() << false << false;
        QTest::newRow("neither") << QList<int> { } << QString() << false << false;
        QTest::newRow("always, one that fills") << QList<int> { 48 } << theme << true << true;
        QTest::newRow("always, none own") << QList<int> { } << theme << true << true;
        QTest::newRow("always, no theme icon") << QList<int> { 48 } << QString() << true << false;
    }

    void choosesThemeIcon()
    {
        QFETCH(QList<int>, own);
        QFETCH(QString, theme);
        QFETCH(bool, always);
        QFETCH(bool, prefers);
        Client client;
        client.themeIcon = theme;
        for (int size : own)
            client.icons.emplace_back(size, size, QImage::Format_ARGB32);
        QCOMPARE(prefersThemeIcon(client, QSize(24, 18), always), prefers);
    }
};

QTEST_GUILESS_MAIN(ClientTest)
#include "client_test.moc"
