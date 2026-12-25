#pragma once

#include "widgets/shelfwidget.h"
#include "widgets/tasklayout.h"

#include <optional>
#include <vector>

class ItemStore;
class WindowModel;
struct Palette;

class Tasks : public ShelfWidget {
    Q_OBJECT

public:
    // Without a model it shows what setClients() gives it and acts on nothing.
    Tasks(const Palette& palette, ItemStore* store, WindowModel* model, QWidget* parent);

    QString id() const override;
    int heightForWidth(int width) const override;
    int minimumHeightForWidth(int width) const override;
    int widthForHeight(int height) const override;
    int minimumWidthForHeight(int height) const override;
    bool wantsSpacing() const override { return false; }
    QWidget* settingsPage() override;
    // Over a task: pin, minimize and the like.
    void addMenuEntries(QMenu& menu, QPoint at) override;
    Q_INVOKABLE void setClients(const std::vector<Client>& clients);
    void setSettings(const TaskSettings& settings);

protected:
    bool event(QEvent* event) override;
    void paintEvent(QPaintEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;

private:
    struct Layout {
        QRect tiles;
        QRect rows;
        int scrollRange = 0;
        // For each task, its button and the height of the capture under it.
        std::vector<QRect> rects;
        std::vector<int> thumbnails;
    };

    void useTitleFont();
    Layout layout() const;
    Layout columnLayout() const;
    Layout rowLayout() const;
    std::optional<std::size_t> taskAt(const Layout& layout, QPoint pos) const;

    const Palette& m_palette;
    ItemStore* m_store;
    TaskSettings m_settings;
    WindowModel* m_model;
    // As given, and in the order the shelf's side shows them.
    std::vector<Client> m_clients;
    std::vector<Client> m_tasks;
    TaskCounts m_counts;
    int m_buttonHeight = 0;
    int m_scroll = 0;
};
