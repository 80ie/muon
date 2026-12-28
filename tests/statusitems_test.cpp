#include "testbus.h"
#include "tray/statusitems.h"

#include <QDBusArgument>
#include <QDBusMessage>
#include <QDBusMetaType>
#include <QDBusObjectPath>
#include <QDBusVirtualObject>
#include <QImage>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;

struct Pixels {
    int width = 0;
    int height = 0;
    QByteArray bytes;
};
Q_DECLARE_METATYPE(Pixels)

struct Tip {
    QString icon;
    QList<Pixels> pixels;
    QString title;
    QString text;
};
Q_DECLARE_METATYPE(Tip)

QDBusArgument& operator<<(QDBusArgument& argument, const Pixels& p)
{
    argument.beginStructure();
    argument << p.width << p.height << p.bytes;
    argument.endStructure();
    return argument;
}

const QDBusArgument& operator>>(const QDBusArgument& argument, Pixels&) { return argument; }

QDBusArgument& operator<<(QDBusArgument& argument, const Tip& tip)
{
    argument.beginStructure();
    argument << tip.icon << tip.pixels << tip.title << tip.text;
    argument.endStructure();
    return argument;
}

const QDBusArgument& operator>>(const QDBusArgument& argument, Tip&) { return argument; }

namespace {

constexpr QLatin1StringView watcherName = "org.kde.StatusNotifierWatcher"_L1;
constexpr QLatin1StringView watcherPath = "/StatusNotifierWatcher"_L1;
constexpr QLatin1StringView itemPath = "/StatusNotifierItem"_L1;

// Answers GetAll with `properties` and any other method with nothing.
class FakeItem : public QDBusVirtualObject {
public:
    explicit FakeItem(const QDBusConnection& connection)
        : bus(connection)
    {
        bus.registerVirtualObject(itemPath, this);
    }
    ~FakeItem() override { QDBusConnection::disconnectFromBus(bus.name()); }

    QString introspect(const QString&) const override { return { }; }

    bool handleMessage(const QDBusMessage& message, const QDBusConnection&) override
    {
        if (message.member() == u"GetAll") {
            bus.send(message.createReply(properties));
            return true;
        }
        QStringList words { message.member() };
        for (const QVariant& argument : message.arguments())
            words.append(argument.toString());
        calls.append(words.join(u' '));
        bus.send(message.createReply());
        return true;
    }

    void signal(const QString& name)
    {
        bus.send(QDBusMessage::createSignal(itemPath, u"org.kde.StatusNotifierItem"_s, name));
    }

    QString address() const { return bus.baseService() + itemPath; }

    QDBusConnection bus;
    QVariantMap properties;
    QStringList calls;
};

class FakeWatcher : public QDBusVirtualObject {
public:
    explicit FakeWatcher(const QDBusConnection& connection)
        : bus(connection)
    {
        bus.registerVirtualObject(watcherPath, this);
        bus.registerService(watcherName);
    }
    ~FakeWatcher() override { QDBusConnection::disconnectFromBus(bus.name()); }

    QString introspect(const QString&) const override { return { }; }

    bool handleMessage(const QDBusMessage& message, const QDBusConnection&) override
    {
        if (message.member() == u"RegisterStatusNotifierHost") {
            hosts.append(message.arguments().value(0).toString());
            bus.send(message.createReply());
        } else {
            bus.send(message.createReply(QVariant::fromValue(QDBusVariant(items))));
        }
        return true;
    }

    void signal(const QString& name, const QString& address)
    {
        QDBusMessage message = QDBusMessage::createSignal(watcherPath, watcherName, name);
        message.setArguments({ address });
        bus.send(message);
    }

    QDBusConnection bus;
    QStringList hosts;
    QStringList items;
};

QStringList titles(const StatusItems& items)
{
    QStringList titles;
    for (const StatusItem& item : items.shown())
        titles.append(item.title);
    return titles;
}

QVariantMap named(const QString& title, const QString& status = u"Active"_s)
{
    return { { u"Title"_s, title }, { u"Status"_s, status } };
}

} // namespace

class StatusItemsTest : public QObject {
    Q_OBJECT

private slots:
    void initTestCase()
    {
        qDBusRegisterMetaType<Pixels>();
        qDBusRegisterMetaType<QList<Pixels>>();
        qDBusRegisterMetaType<Tip>();
        QVERIFY(m_bus.start());
    }

    void comeAndGo()
    {
        FakeWatcher watcher(m_bus.connection());
        FakeItem first(m_bus.connection());
        FakeItem second(m_bus.connection());
        first.properties = named(u"first"_s);
        second.properties = named(u"second"_s);
        watcher.items = { first.address() };
        StatusItems items(m_bus.connection(), nullptr);
        QTRY_COMPARE(titles(items), QStringList { u"first"_s });
        QCOMPARE(watcher.hosts.size(), 1);
        QVERIFY(watcher.hosts[0].startsWith(u"org.kde.StatusNotifierHost-"));

        watcher.signal(u"StatusNotifierItemRegistered"_s, second.address());
        QTRY_COMPARE(titles(items), QStringList({ u"first"_s, u"second"_s }));
        watcher.signal(u"StatusNotifierItemUnregistered"_s, first.address());
        QTRY_COMPARE(titles(items), QStringList { u"second"_s });
    }

    void watcherRestarts()
    {
        FakeItem item(m_bus.connection());
        item.properties = named(u"item"_s);
        StatusItems items(m_bus.connection(), nullptr);
        for (int start = 0; start < 2; ++start) {
            FakeWatcher watcher(m_bus.connection());
            watcher.items = { item.address() };
            // The list is read when the name is taken, which may be before it is filled here.
            watcher.signal(u"StatusNotifierItemRegistered"_s, item.address());
            QTRY_COMPARE(titles(items), QStringList { u"item"_s });
            QTRY_VERIFY(!watcher.hosts.isEmpty());
            watcher.bus.unregisterService(watcherName);
            QTRY_VERIFY(items.shown().empty());
        }
    }

    void followsSignals()
    {
        FakeWatcher watcher(m_bus.connection());
        FakeItem item(m_bus.connection());
        item.properties = named(u"before"_s);
        watcher.items = { item.address() };
        StatusItems items(m_bus.connection(), nullptr);
        QTRY_COMPARE(titles(items), QStringList { u"before"_s });
        item.properties = named(u"after"_s);
        item.signal(u"NewTitle"_s);
        QTRY_COMPARE(titles(items), QStringList { u"after"_s });
        item.properties = named(u"after"_s, u"Passive"_s);
        item.signal(u"NewStatus"_s);
        QTRY_VERIFY(items.shown().empty());
    }

    void describes()
    {
        FakeWatcher watcher(m_bus.connection());
        FakeItem item(m_bus.connection());
        item.properties = named(u"title"_s);
        item.properties[u"ToolTip"_s]
            = QVariant::fromValue(Tip { { }, { { 1, 1, QByteArray(4, 'x') } }, u"tip"_s, { } });
        item.properties[u"Menu"_s] = QVariant::fromValue(QDBusObjectPath(u"/MenuBar"_s));
        item.properties[u"ItemIsMenu"_s] = true;
        watcher.items = { item.address() };
        StatusItems items(m_bus.connection(), nullptr);
        QTRY_COMPARE(titles(items), QStringList { u"tip"_s });
        QCOMPARE(items.shown()[0].menu, u"/MenuBar"_s);
        QVERIFY(items.shown()[0].isMenu);
        item.properties[u"Menu"_s] = QVariant::fromValue(QDBusObjectPath(u"/NO_DBUSMENU"_s));
        item.signal(u"NewMenu"_s);
        QTRY_COMPARE(items.shown()[0].menu, QString());
    }

    void pixmaps()
    {
        FakeWatcher watcher(m_bus.connection());
        FakeItem item(m_bus.connection());
        item.properties = named(u"item"_s);
        // Alpha, red, green, blue, and an image that says it is larger than it is.
        item.properties[u"IconPixmap"_s] = QVariant::fromValue(
            QList<Pixels> { { 2, 1, QByteArray("\xff\x10\x20\x30\xff\x40\x50\x60", 8) },
                { 100, 100, QByteArray(8, 'x') } });
        watcher.items = { item.address() };
        StatusItems items(m_bus.connection(), nullptr);
        QTRY_COMPARE(items.shown().size(), 1u);
        const QIcon icon = items.shown()[0].icon;
        QCOMPARE(icon.availableSizes(), QList<QSize> { QSize(2, 1) });
        const QImage image = icon.pixmap(2, 1).toImage();
        QCOMPARE(image.pixelColor(0, 0), QColor(0x10, 0x20, 0x30));
        QCOMPARE(image.pixelColor(1, 0), QColor(0x40, 0x50, 0x60));
    }

    void iconOfItsOwn()
    {
        QTemporaryDir dir;
        QImage image(16, 16, QImage::Format_RGB32);
        image.fill(Qt::red);
        QVERIFY(QDir(dir.path()).mkpath(u"hicolor/16x16/apps"_s));
        QVERIFY(image.save(dir.filePath(u"plain.png"_s)));
        QVERIFY(image.save(dir.filePath(u"hicolor/16x16/apps/themed.png"_s)));
        FakeWatcher watcher(m_bus.connection());
        FakeItem item(m_bus.connection());
        item.properties = named(u"item"_s);
        item.properties[u"IconThemePath"_s] = dir.path();
        watcher.items = { item.address() };
        StatusItems items(m_bus.connection(), nullptr);
        QTRY_COMPARE(items.shown().size(), 1u);
        for (const QString& name : { u"plain"_s, u"themed"_s }) {
            item.properties[u"IconName"_s] = name;
            QVERIFY(items.shown()[0].icon.isNull());
            item.signal(u"NewIcon"_s);
            QTRY_COMPARE(items.shown()[0].icon.availableSizes(), QList<QSize> { QSize(16, 16) });
            item.properties[u"IconName"_s] = QString();
            item.signal(u"NewIcon"_s);
            QTRY_VERIFY(items.shown()[0].icon.isNull());
        }
    }

    void attention()
    {
        QTemporaryDir dir;
        QVERIFY(QImage(16, 16, QImage::Format_RGB32).save(dir.filePath(u"calm.png"_s)));
        QVERIFY(QImage(24, 24, QImage::Format_RGB32).save(dir.filePath(u"alarm.png"_s)));
        FakeWatcher watcher(m_bus.connection());
        FakeItem item(m_bus.connection());
        item.properties = named(u"item"_s);
        item.properties[u"IconThemePath"_s] = dir.path();
        item.properties[u"IconName"_s] = u"calm"_s;
        item.properties[u"AttentionIconName"_s] = u"alarm"_s;
        watcher.items = { item.address() };
        StatusItems items(m_bus.connection(), nullptr);
        QTRY_COMPARE(items.shown().size(), 1u);
        QCOMPARE(items.shown()[0].icon.availableSizes(), QList<QSize> { QSize(16, 16) });
        item.properties[u"Status"_s] = u"NeedsAttention"_s;
        item.signal(u"NewStatus"_s);
        QTRY_COMPARE(items.shown()[0].icon.availableSizes(), QList<QSize> { QSize(24, 24) });
    }

    void calls()
    {
        FakeWatcher watcher(m_bus.connection());
        FakeItem item(m_bus.connection());
        item.properties = named(u"item"_s);
        watcher.items = { item.address() };
        StatusItems items(m_bus.connection(), nullptr);
        QTRY_COMPARE(items.shown().size(), 1u);
        const StatusItem shown = items.shown()[0];
        items.provideToken(shown, u"token"_s);
        items.activate(shown, { 3, 4 });
        items.activateSecond(shown, { 5, 6 });
        items.openMenu(shown, { 7, 8 });
        items.scroll(shown, -120, Qt::Vertical);
        const QStringList expected { u"ProvideXdgActivationToken token"_s, u"Activate 3 4"_s,
            u"SecondaryActivate 5 6"_s, u"ContextMenu 7 8"_s, u"Scroll -120 vertical"_s };
        QTRY_COMPARE(item.calls, expected);
    }

private:
    TestBus m_bus;
};

QTEST_MAIN(StatusItemsTest)
#include "statusitems_test.moc"
