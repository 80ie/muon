#pragma once

#include <QDBusConnection>
#include <QDBusPendingCall>
#include <QDBusServiceWatcher>
#include <QIcon>
#include <QObject>
#include <QPoint>
#include <QString>

#include <vector>

class QDBusMessage;

// An icon a program keeps in the tray, as its StatusNotifierItem describes it.
struct StatusItem {
    // The bus name and the path of its object.
    QString service;
    QString path;
    // The unique name its signals come from.
    QString owner;
    QString title;
    QIcon icon;
    // The path of the menu it leaves to the tray to show, on the same service, or empty.
    QString menu;
    // A click opens the menu, since the program does nothing else with one.
    bool isMenu = false;
    // It asks for no room now, or has yet to answer.
    bool passive = true;
};

// The images in an icon's a(iiay) value, in 32-bit big-endian ARGB. Any that is cut short is left
// out.
std::vector<QImage> statusPixmaps(const QVariant& value);

// The items on a bus, from the watcher that programs register them with. Who runs the watcher is
// the desktop's business: in Plasma, kded.
class StatusItems : public QObject {
    Q_OBJECT

public:
    StatusItems(const QDBusConnection& bus, QObject* parent);

    // Those that are not passive, in the order they came.
    std::vector<StatusItem> shown() const;
    // What a click, a middle click and the wheel over an item ask of its program, and its own menu
    // where it has no other. `at` is where on the screen. The reply to a click is an error from a
    // program that has only a menu.
    QDBusPendingCall activate(const StatusItem& item, QPoint at);
    void activateSecond(const StatusItem& item, QPoint at);
    void openMenu(const StatusItem& item, QPoint at);
    void scroll(const StatusItem& item, int by, Qt::Orientation orientation);
    // Hands the program the compositor's leave to raise its window.
    void provideToken(const StatusItem& item, const QString& token);

signals:
    void changed();

private slots:
    // QtDBus connects a bus signal only to a slot named by its signature.
    void added(const QString& address);
    void removed(const QString& address);
    void itemSignal(const QDBusMessage& message);

private:
    void join();
    void fetch(const QString& service, const QString& path);
    void apply(StatusItem& item, const QVariantMap& properties);
    QDBusPendingCall call(
        const StatusItem& item, const QString& method, const QVariantList& arguments);
    StatusItem* find(const QString& service, const QString& path);

    QDBusConnection m_bus;
    QDBusServiceWatcher m_watcher;
    std::vector<StatusItem> m_items;
};
