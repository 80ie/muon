#include "tray/statusitems.h"
#include "dbus/onreply.h"
#include "windows/appicons.h"

#include <QCoreApplication>
#include <QDBusArgument>
#include <QDBusConnectionInterface>
#include <QDBusObjectPath>
#include <QDBusVariant>
#include <QDir>
#include <QDirIterator>
#include <QImage>
#include <QPixmap>
#include <QtEndian>

#include <algorithm>
#include <iterator>
#include <utility>

using namespace Qt::StringLiterals;

namespace {

constexpr QLatin1StringView watcherService = "org.kde.StatusNotifierWatcher"_L1;
constexpr QLatin1StringView watcherPath = "/StatusNotifierWatcher"_L1;
constexpr QLatin1StringView itemInterface = "org.kde.StatusNotifierItem"_L1;
constexpr QLatin1StringView propertiesInterface = "org.freedesktop.DBus.Properties"_L1;

// The watcher lists an item as its service and its path in one.
std::pair<QString, QString> split(const QString& address)
{
    const qsizetype slash = address.indexOf(u'/');
    if (slash < 0)
        return { address, u"/StatusNotifierItem"_s };
    return { address.first(slash), address.sliced(slash) };
}

// The icon called `name` in a program's own directory, which may be laid out as a theme or not at
// all.
QIcon iconIn(const QString& directory, const QString& name)
{
    QIcon icon;
    if (directory.isEmpty() || name.isEmpty())
        return icon;
    const QStringList files { name + u".svg"_s, name + u".png"_s };
    for (const QFileInfo& file : QDir(directory).entryInfoList(files, QDir::Files))
        icon.addFile(file.filePath());
    QDirIterator themed(
        directory + u"/hicolor"_s, files, QDir::Files, QDirIterator::Subdirectories);
    while (themed.hasNext())
        icon.addFile(themed.next());
    return icon;
}

QIcon iconOf(const QVariantMap& properties, const QString& kind)
{
    const QString name = properties.value(kind + u"Name"_s).toString();
    if (const QIcon own = iconIn(properties.value(u"IconThemePath"_s).toString(), name);
        !own.isNull())
        return own;
    if (const QIcon named = appIcon(name); !named.isNull())
        return named;
    QIcon icon;
    for (const QImage& image : statusPixmaps(properties.value(kind + u"Pixmap"_s)))
        icon.addPixmap(QPixmap::fromImage(image));
    return icon;
}

// The title in a tooltip's (sa(iiay)ss) value.
QString tipOf(const QVariant& value)
{
    QString title;
    const auto argument = value.value<QDBusArgument>();
    if (argument.currentSignature() != u"(sa(iiay)ss)")
        return title;
    argument.beginStructure();
    argument.asVariant();
    argument.asVariant();
    argument >> title;
    argument.asVariant();
    argument.endStructure();
    return title;
}

} // namespace

std::vector<QImage> statusPixmaps(const QVariant& value)
{
    std::vector<QImage> images;
    if (value.metaType() != QMetaType::fromType<QDBusArgument>())
        return images;
    const auto argument = value.value<QDBusArgument>();
    if (argument.currentSignature() != u"a(iiay)")
        return images;
    argument.beginArray();
    while (!argument.atEnd()) {
        int width = 0;
        int height = 0;
        QByteArray pixels;
        argument.beginStructure();
        argument >> width >> height >> pixels;
        argument.endStructure();
        if (width <= 0 || height <= 0 || pixels.size() / 4 / width < height)
            continue;
        QImage image(width, height, QImage::Format_ARGB32);
        qFromBigEndian<quint32>(pixels.constData(), qsizetype(width) * height, image.bits());
        images.push_back(std::move(image));
    }
    argument.endArray();
    return images;
}

StatusItems::StatusItems(const QDBusConnection& bus, QObject* parent)
    : QObject(parent)
    , m_bus(bus)
    , m_watcher(watcherService, bus, QDBusServiceWatcher::WatchForOwnerChange)
{
    connect(&m_watcher, &QDBusServiceWatcher::serviceUnregistered, this, [this] {
        m_items.clear();
        emit changed();
    });
    connect(&m_watcher, &QDBusServiceWatcher::serviceRegistered, this, &StatusItems::join);
    m_bus.connect(watcherService, watcherPath, watcherService, u"StatusNotifierItemRegistered"_s,
        this, SLOT(added(QString)));
    m_bus.connect(watcherService, watcherPath, watcherService, u"StatusNotifierItemUnregistered"_s,
        this, SLOT(removed(QString)));
    // Any signal of any item: each says no more than that something is new.
    m_bus.connect(
        QString(), QString(), itemInterface, QString(), this, SLOT(itemSignal(QDBusMessage)));
    join();
}

// Programs look for a host before they give the watcher an item, and the watcher knows one by the
// form of its name.
void StatusItems::join()
{
    const QString host
        = u"org.kde.StatusNotifierHost-%1-muon"_s.arg(QCoreApplication::applicationPid());
    m_bus.interface()->asyncCall(u"RequestName"_s, host, 0u);
    QDBusMessage hello = QDBusMessage::createMethodCall(
        watcherService, watcherPath, watcherService, u"RegisterStatusNotifierHost"_s);
    hello.setArguments({ host });
    m_bus.asyncCall(hello);
    QDBusMessage list = QDBusMessage::createMethodCall(
        watcherService, watcherPath, propertiesInterface, u"Get"_s);
    list.setArguments({ QString(watcherService), u"RegisteredStatusNotifierItems"_s });
    onReply(m_bus.asyncCall(list), this, [this](const QDBusMessage& reply) {
        const auto addresses = reply.arguments().value(0).value<QDBusVariant>().variant();
        for (const QString& address : addresses.toStringList())
            added(address);
    });
}

std::vector<StatusItem> StatusItems::shown() const
{
    std::vector<StatusItem> shown;
    std::ranges::copy_if(
        m_items, std::back_inserter(shown), [](const StatusItem& item) { return !item.passive; });
    return shown;
}

void StatusItems::added(const QString& address)
{
    const auto [service, path] = split(address);
    if (find(service, path))
        return;
    StatusItem& item = m_items.emplace_back();
    item.service = service;
    item.path = path;
    onReply(m_bus.interface()->asyncCall(u"GetNameOwner"_s, service), this,
        [this, service, path](const QDBusMessage& reply) {
            StatusItem* item = find(service, path);
            if (!item || reply.type() != QDBusMessage::ReplyMessage)
                return;
            item->owner = reply.arguments().value(0).toString();
            fetch(service, path);
        });
}

void StatusItems::removed(const QString& address)
{
    const auto [service, path] = split(address);
    std::erase_if(m_items,
        [&](const StatusItem& item) { return item.service == service && item.path == path; });
    emit changed();
}

void StatusItems::itemSignal(const QDBusMessage& message)
{
    for (const StatusItem& item : m_items)
        if (item.owner == message.service() && item.path == message.path())
            return fetch(item.service, item.path);
}

void StatusItems::fetch(const QString& service, const QString& path)
{
    QDBusMessage get
        = QDBusMessage::createMethodCall(service, path, propertiesInterface, u"GetAll"_s);
    get.setArguments({ QString(itemInterface) });
    onReply(m_bus.asyncCall(get), this, [this, service, path](const QDBusMessage& reply) {
        StatusItem* item = find(service, path);
        if (!item)
            return;
        if (reply.type() != QDBusMessage::ReplyMessage) {
            qWarning("tray: %s%s: %s", qUtf8Printable(service), qUtf8Printable(path),
                qUtf8Printable(reply.errorMessage()));
            return;
        }
        apply(*item, qdbus_cast<QVariantMap>(reply.arguments().value(0)));
        emit changed();
    });
}

void StatusItems::apply(StatusItem& item, const QVariantMap& properties)
{
    const QString status = properties.value(u"Status"_s).toString();
    item.icon = status == u"NeedsAttention" ? iconOf(properties, u"AttentionIcon"_s) : QIcon();
    if (item.icon.isNull())
        item.icon = iconOf(properties, u"Icon"_s);
    item.title = tipOf(properties.value(u"ToolTip"_s));
    if (item.title.isEmpty())
        item.title = properties.value(u"Title"_s).toString();
    item.menu = properties.value(u"Menu"_s).value<QDBusObjectPath>().path();
    // What KDE's own library names where there is none.
    if (item.menu == u"/NO_DBUSMENU" || item.menu == u"/")
        item.menu.clear();
    item.isMenu = properties.value(u"ItemIsMenu"_s).toBool();
    item.passive = status == u"Passive";
}

QDBusPendingCall StatusItems::activate(const StatusItem& item, QPoint at)
{
    return call(item, u"Activate"_s, { at.x(), at.y() });
}

void StatusItems::activateSecond(const StatusItem& item, QPoint at)
{
    call(item, u"SecondaryActivate"_s, { at.x(), at.y() });
}

void StatusItems::openMenu(const StatusItem& item, QPoint at)
{
    call(item, u"ContextMenu"_s, { at.x(), at.y() });
}

void StatusItems::scroll(const StatusItem& item, int by, Qt::Orientation orientation)
{
    call(
        item, u"Scroll"_s, { by, orientation == Qt::Horizontal ? u"horizontal"_s : u"vertical"_s });
}

void StatusItems::provideToken(const StatusItem& item, const QString& token)
{
    call(item, u"ProvideXdgActivationToken"_s, { token });
}

QDBusPendingCall StatusItems::call(
    const StatusItem& item, const QString& method, const QVariantList& arguments)
{
    QDBusMessage message
        = QDBusMessage::createMethodCall(item.service, item.path, itemInterface, method);
    message.setArguments(arguments);
    return m_bus.asyncCall(message);
}

StatusItem* StatusItems::find(const QString& service, const QString& path)
{
    const auto item = std::ranges::find_if(
        m_items, [&](const StatusItem& i) { return i.service == service && i.path == path; });
    return item == m_items.end() ? nullptr : &*item;
}
