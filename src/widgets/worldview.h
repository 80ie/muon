#pragma once

#include "widgets/shelfwidget.h"
#include "widgets/worldlayout.h"
#include "x11/pages.h"

#include <QHash>
#include <QImage>
#include <QPoint>
#include <QProcess>
#include <QRect>
#include <QSize>
#include <QStringList>
#include <QTimer>

#include <optional>

class ForeignSlot;
class ItemStore;
class WindowModel;
struct Palette;

struct WorldViewSettings {
    // FvwmPager in place of World View's own drawing, which the rest of the settings are for.
    bool pager = false;
    // Only the desk fvwm is on, instead of desks 0 and 1.
    bool currentDesk = false;
    // Each page's height as a percent of its width; unset takes the screen's proportions.
    std::optional<int> deskHeight;
    // A 16 px icon in each window; with the pager, FvwmPager's MiniIcons.
    bool icons = true;
    // Whether muon draws the windows; not the pager's.
    WorldFrames frames = WorldFrames::BySize;

    bool operator==(const WorldViewSettings&) const = default;
};

// The settings the store holds, the defaults for what it does not.
WorldViewSettings readWorldViewSettings(const ItemStore& store);
// Whether fvwm takes commands here: FvwmMFL's socket is there and FvwmCommand is installed.
bool fvwmReachable();
// The pager's size at `width`, with desk labels `labelHeight` tall: its desks stacked, each a
// label over a page in the proportions of `screen` or as tall as the settings make it.
QSize pagerSize(int width, QSize screen, int labelHeight, const WorldViewSettings& settings);
// Where the pager goes in a World View of size `widget`: inside the well and its bevel.
QRect pagerArea(QSize widget);
// `font` as an Xft font name fvwm can load.
QString xftName(const QFont& font);
// The fvwm commands that color the pager in World View's colors.
QStringList pagerColorsets(const Palette& palette);
// The fvwm commands that start the pager afresh at `size` in the screen's pixels, its labels in the
// Xft font `font`.
QStringList pagerLaunch(
    const Palette& palette, const QString& font, QSize size, const WorldViewSettings& settings);

// The pages of the desk in view and the windows on them, as Photon draws its World View; or, with
// the pager setting, FvwmPager in a foreign slot, which sizes its grid at start and so needs a new
// pager for a new size. Without a window model it shows an empty world and sends nothing.
class WorldView : public ShelfWidget {
    Q_OBJECT

public:
    WorldView(const Palette& palette, ItemStore* store, WindowModel* windows, QWidget* parent);
    ~WorldView() override;

    QString id() const override;
    int heightForWidth(int width) const override;
    // The pager sits in a box the panel draws; the pane draws its own.
    bool wantsBox() const override { return m_settings.pager; }
    void paletteSettled() override;
    QWidget* settingsPage() override;
    void setSettings(const WorldViewSettings& settings);
    Q_INVOKABLE void setWorld(const World& world);
    // The screen whose proportions the pages take where the settings give no desk height. It
    // follows the primary screen's virtual geometry as that changes.
    void setScreen(QSize size);

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;

private:
    void startPager();
    void stopPager();
    void launch();
    void failed(const QByteArray& why);
    void relaunchSoon();
    void send(const QStringList& commands);
    void flush();
    void handOff();
    // The icons of the windows in the world: all of them again, or only those not yet looked up.
    void loadIcons(bool all);

    const Palette& m_palette;
    ItemStore* m_store;
    WorldViewSettings m_settings;
    WindowModel* m_windows;
    World m_world;
    // By window id, looked up when the world or a window changes, not in every paint.
    QHash<quint32, QImage> m_icons;
    QSize m_screen;
    // Only while the pager is on.
    ForeignSlot* m_slot = nullptr;
    QTimer m_settle;
    // The size the pager was last started at, and whether its window has yet to arrive.
    QSize m_launched;
    bool m_launching = false;
    QTimer m_deadline;
    int m_retries = 0;
    QProcess m_fvwm;
    QStringList m_queued;
    // The window the middle button went down on, where, and where the pointer is now. Dragged once
    // the pointer has moved far enough.
    struct Grab {
        quint32 window = 0;
        QPoint pressed;
        QPoint pointer;
        bool dragging = false;
    };
    std::optional<Grab> m_grab;
};
