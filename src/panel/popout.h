#pragma once

#include <QTimer>
#include <QWidget>

#include <optional>

class ShelfWidget;
struct Palette;

// A widget out of the panel, in a normal window of its own whose WM_CLASS is "muon-<id>",
// "Muon", so that a window manager rule can pick it out. The window keeps to the widget's
// natural height at its width.
class PopOut : public QWidget {
    Q_OBJECT

public:
    // Takes `widget` from wherever it is, to hold it `width` wide under the title `title`.
    PopOut(ShelfWidget& widget, const QString& title, int width, const Palette& palette);

    ShelfWidget& widget() const { return m_widget; }
    // Moves a window whose frame opens past `area` back into it, once.
    void keepWithin(const QRect& area) { m_within = area; }

signals:
    // The window was closed, and the widget wants to go back.
    void closing();
    // The window's frame has stayed at `at` for a moment after moving.
    void settled(QPoint at);
    // A right click that the widget left alone: `at` in the widget's coordinates, `global` on
    // the screen.
    void menuRequested(QPoint at, QPoint global);

protected:
    void showEvent(QShowEvent* event) override;
    void closeEvent(QCloseEvent* event) override;
    void contextMenuEvent(QContextMenuEvent* event) override;
    void moveEvent(QMoveEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void paintEvent(QPaintEvent* event) override;

private:
    void fit();

    const Palette& m_palette;
    ShelfWidget& m_widget;
    QTimer m_settle;
    std::optional<QRect> m_within;
};
