#pragma once

#include "tray/statusitems.h"
#include "widgets/shelfwidget.h"

#include <optional>

struct Palette;

// The system tray where there is no X: the icons programs register over D-Bus, drawn by muon.
class StatusTray : public ShelfWidget {
    Q_OBJECT

public:
    StatusTray(const Palette& palette, QWidget* parent);

    QString id() const override;
    int heightForWidth(int width) const override;

protected:
    bool event(QEvent* event) override;
    void paintEvent(QPaintEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;
    void contextMenuEvent(QContextMenuEvent* event) override;

private:
    void show(const std::vector<StatusItem>& items);
    QRect slotRect(std::size_t index) const;
    std::optional<StatusItem> itemAt(QPoint pos) const;
    void activate(const StatusItem& item, QPoint at);
    void openMenu(const StatusItem& item, QPoint at);

    const Palette& m_palette;
    StatusItems m_items;
    std::vector<StatusItem> m_shown;
};
