#include "wayland/statustray.h"
#include "dbus/onreply.h"
#include "palette/palette.h"
#include "widgets/trayslot.h"
#include "windows/appicons.h"

#include <KWaylandExtras>
#include <QContextMenuEvent>
#include <QFuture>
#include <QHelpEvent>
#include <QMenu>
#include <QPainter>
#include <QTextDocument>
#include <QToolTip>
#include <dbusmenuimporter.h>

using namespace Qt::StringLiterals;

namespace {

// An item's menu, asked of its program over D-Bus. The program is told when it opens and closes.
class ItemMenu : public DBusMenuImporter {
public:
    ItemMenu(const StatusItem& item, QWidget* tray)
        : DBusMenuImporter(item.service, item.menu, tray)
        , m_tray(tray)
    {
    }

protected:
    QMenu* createMenu(QWidget* parent) override
    {
        QMenu* menu = DBusMenuImporter::createMenu(parent ? parent : m_tray);
        menu->setFont(m_tray->font());
        return menu;
    }

    QIcon iconForName(const QString& name) override { return appIcon(name); }

private:
    QWidget* m_tray;
};

} // namespace

StatusTray::StatusTray(const Palette& palette, QWidget* parent)
    : ShelfWidget(parent)
    , m_palette(palette)
    , m_items(QDBusConnection::sessionBus(), nullptr)
{
    connect(&m_items, &StatusItems::changed, this, [this] { show(m_items.shown()); });
}

QString StatusTray::id() const { return u"tray"_s; }

int StatusTray::heightForWidth(int width) const { return trayHeight(width, int(m_shown.size())); }

void StatusTray::show(const std::vector<StatusItem>& items)
{
    const int before = heightForWidth(width());
    m_shown = items;
    if (heightForWidth(width()) != before)
        emit lengthChanged();
    update();
}

QRect StatusTray::slotRect(std::size_t index) const
{
    const int columns = trayColumns(width());
    return { trayInset + int(index) % columns * traySlot, int(index) / columns * traySlot, traySlot,
        traySlot };
}

std::optional<StatusItem> StatusTray::itemAt(QPoint pos) const
{
    for (std::size_t i = 0; i < m_shown.size(); ++i)
        if (slotRect(i).contains(pos))
            return m_shown[i];
    return std::nullopt;
}

bool StatusTray::event(QEvent* event)
{
    if (event->type() != QEvent::ToolTip)
        return ShelfWidget::event(event);
    const auto* help = static_cast<QHelpEvent*>(event);
    const std::optional<StatusItem> item = itemAt(help->pos());
    if (item && !item->title.isEmpty()) {
        QToolTip::showText(help->globalPos(), Qt::convertFromPlainText(item->title), this);
    } else {
        QToolTip::hideText();
        event->ignore();
    }
    return true;
}

void StatusTray::paintEvent(QPaintEvent*)
{
    QPainter p(this);
    p.fillRect(rect(), m_palette.face);
    constexpr int margin = (traySlot - trayIcon) / 2;
    for (std::size_t i = 0; i < m_shown.size(); ++i)
        m_shown[i].icon.paint(&p, slotRect(i).adjusted(margin, margin, -margin, -margin));
}

void StatusTray::mouseReleaseEvent(QMouseEvent* event)
{
    const std::optional<StatusItem> item = itemAt(event->position().toPoint());
    const QPoint at = event->globalPosition().toPoint();
    if (!item)
        return;
    if (event->button() == Qt::MiddleButton)
        m_items.activateSecond(*item, at);
    else if (event->button() == Qt::LeftButton && item->isMenu)
        openMenu(*item, at);
    else if (event->button() == Qt::LeftButton)
        activate(*item, at);
}

void StatusTray::wheelEvent(QWheelEvent* event)
{
    const std::optional<StatusItem> item = itemAt(event->position().toPoint());
    const QPoint by = event->angleDelta();
    if (!item)
        event->ignore();
    else if (by.y() != 0)
        m_items.scroll(*item, by.y(), Qt::Vertical);
    else if (by.x() != 0)
        m_items.scroll(*item, by.x(), Qt::Horizontal);
}

// A click on no icon is left to the shelf, for its own menu.
void StatusTray::contextMenuEvent(QContextMenuEvent* event)
{
    if (const std::optional<StatusItem> item = itemAt(event->pos()))
        openMenu(*item, event->globalPos());
    else
        event->ignore();
}

// The compositor lets the program raise its window only with a token of this click.
void StatusTray::activate(const StatusItem& item, QPoint at)
{
    KWaylandExtras::xdgActivationToken(window()->windowHandle(), { })
        .then(this, [this, item, at](const QString& token) {
            m_items.provideToken(item, token);
            onReply(m_items.activate(item, at), this, [this, item, at](const QDBusMessage& reply) {
                if (reply.errorName() == u"org.freedesktop.DBus.Error.UnknownMethod")
                    openMenu(item, at);
            });
        });
}

void StatusTray::openMenu(const StatusItem& item, QPoint at)
{
    KWaylandExtras::xdgActivationToken(window()->windowHandle(), { })
        .then(this, [this, item](const QString& token) { m_items.provideToken(item, token); });
    if (item.menu.isEmpty()) {
        m_items.openMenu(item, at);
        return;
    }
    auto* menu = new ItemMenu(item, this);
    connect(menu, &DBusMenuImporter::menuUpdated, menu, [menu, at] {
        if (menu->menu()->isEmpty())
            menu->deleteLater();
        else
            menu->menu()->popup(at);
    });
    connect(menu->menu(), &QMenu::aboutToHide, menu, &QObject::deleteLater);
    menu->updateMenu();
}
