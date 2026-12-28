#pragma once

#include "widgets/shelfwidget.h"

#include <QRect>
#include <QStringList>
#include <QTimer>

#include <span>

class ForeignSlot;
class XWindowModel;
struct Palette;

// The stalonetray command line for a tray `columns` icons wide on a screen of `ratio` device pixels
// to each of Qt's. It names no rc file, so that nothing but these arguments sets it up, and no
// color, since it takes the slot's.
QStringList trayArguments(int columns, qreal ratio);
// Whether `commandLine`, a program and its arguments, is stalonetray started the way
// `trayArguments` does at any width and scale, which the arguments alone tell from another
// program's stalonetray.
bool isMuonTray(const QStringList& commandLine);
// How many icons fit across a tray widget `width` wide, less its inset on each side.
int trayColumns(int width);
// The height of a tray widget `width` wide holding `icons`, at least one row.
int trayHeight(int width, int icons);
// How many of stalonetray's child windows, at `geometries`, are icons: it keeps two 1x1 windows of
// its own there.
int countIcons(std::span<const QRect> geometries);

// The system tray: stalonetray, launched by the panel and held in a foreign slot, as tall as its
// icons need. It outlives the panel, and the next panel takes it back. Without a window model it
// is empty face and launches nothing.
class Tray : public ShelfWidget {
    Q_OBJECT

public:
    Tray(const Palette& palette, XWindowModel* windows, QWidget* parent);
    ~Tray() override;

    QString id() const override;
    int heightForWidth(int width) const override;
    void paletteSettled() override;

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void showEvent(QShowEvent* event) override;

private:
    void adopt();
    void takeBack(quint32 window, const QStringList& arguments);
    void reconcile();
    void start(const QStringList& arguments);
    void stop();
    void mark();
    void recolor();
    void measure();
    void setIcons(int icons);

    const Palette& m_palette;
    XWindowModel* m_windows;
    ForeignSlot* m_slot = nullptr;
    // What the stalonetray held or on its way was given, or empty if there is none.
    QStringList m_arguments;
    bool m_stopping = false;
    int m_icons = 0;
    QTimer m_measure;
    QTimer m_reconcile;
};
