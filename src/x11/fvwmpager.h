#pragma once

#include "widgets/foreignslot.h"
#include "widgets/worldview.h"

#include <QRect>
#include <QSize>
#include <QStringList>
#include <QTimer>

class FvwmCommands;
class QFont;

// The well stands in from the widget's sides, and the pager in from the well's edges.
constexpr int pagerWellMargin = 6;
constexpr int pagerWellInset = 4;

// The height of the pager's desk labels in `font`, on a screen of pixel ratio `ratio`.
int pagerLabelHeight(const QFont& font, qreal ratio);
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

// FvwmPager in a foreign slot. It sizes its grid at start, so a new size or setting needs a new
// pager. The module is killed with the widget.
class FvwmPager : public ForeignSlot {
    Q_OBJECT

public:
    FvwmPager(WindowModel& windows, const Palette& palette, const WorldViewSettings& settings,
        FvwmCommands& fvwm, QWidget* parent);
    ~FvwmPager() override;

    // For settings that changed.
    void relaunch();
    // For a palette that settled.
    void recolor();
    // Retries the launch in flight; false if there is none.
    bool launchFailed(const QByteArray& why);

protected:
    void resizeEvent(QResizeEvent* event) override;

private:
    void launch();
    void relaunchSoon();

    const Palette& m_palette;
    const WorldViewSettings& m_settings;
    FvwmCommands& m_fvwm;
    QTimer m_settle;
    // The size the pager was last started at, and whether its window has yet to arrive.
    QSize m_launched;
    bool m_launching = false;
    QTimer m_deadline;
    int m_retries = 0;
};
