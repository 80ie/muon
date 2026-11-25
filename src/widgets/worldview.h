#pragma once

#include "widgets/shelfwidget.h"

#include <QProcess>
#include <QRect>
#include <QSize>
#include <QStringList>
#include <QTimer>

#include <optional>

class ForeignSlot;
class WindowModel;
struct Palette;

struct WorldViewSettings {
    // Only the desk fvwm is on, instead of desks 0 and 1.
    bool currentDesk = false;
    // Each page's height as a percent of its width; unset takes the screen's proportions.
    std::optional<int> deskHeight;

    bool operator==(const WorldViewSettings&) const = default;
};

// Whether fvwm takes commands here: FvwmMFL's socket is there and FvwmCommand is installed.
bool fvwmReachable();
// The pager's size at `width`, with desk labels `labelHeight` tall: its desks stacked, each a
// label over a page in the proportions of `screen` or as tall as the settings make it.
QSize pagerSize(int width, QSize screen, int labelHeight, const WorldViewSettings& settings);
// Where the pager goes in a World View of size `widget`: inside the well and its bevel.
QRect pagerArea(QSize widget);
// `font` as an Xft font name fvwm can load.
QString xftName(const QFont& font);
// The fvwm commands that color the pager from the palette.
QStringList pagerColorsets(const Palette& palette);
// The fvwm commands that start the pager afresh at `size` in the screen's pixels, its labels in the
// Xft font `font`.
QStringList pagerLaunch(
    const Palette& palette, const QString& font, QSize size, const WorldViewSettings& settings);

// FvwmPager in a foreign slot, showing desks 0 and 1 or the current one. FvwmPager sizes its grid
// when it starts, so a new size or new settings mean a new pager. Without a window model it is an
// empty well and sends fvwm nothing.
class WorldView : public ShelfWidget {
    Q_OBJECT

public:
    WorldView(const Palette& palette, const WorldViewSettings& settings, WindowModel* windows,
        QWidget* parent);
    ~WorldView() override;

    QString id() const override;
    int heightForWidth(int width) const override;
    void paletteSettled() override;
    QWidget* settingsPage() override;
    void setSettings(const WorldViewSettings& settings);
    // The screen whose proportions the pages take where the settings give no desk height. It
    // follows the primary screen's virtual geometry as that changes.
    void setScreen(QSize size);

signals:
    void settingsChosen(const WorldViewSettings& settings);

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

private:
    void launch();
    void failed(const QByteArray& why);
    void relaunchSoon();
    void send(const QStringList& commands);
    void flush();

    const Palette& m_palette;
    WorldViewSettings m_settings;
    QSize m_screen;
    ForeignSlot* m_slot = nullptr;
    QTimer m_settle;
    // The size the pager was last started at, and whether its window has yet to arrive.
    QSize m_launched;
    bool m_launching = false;
    QTimer m_deadline;
    int m_retries = 0;
    QProcess m_fvwm;
    QStringList m_queued;
};
