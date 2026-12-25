#pragma once

#include "paint/font.h"
#include "widgets/shelfwidget.h"

#include <QDateTime>
#include <QTimer>

#include <vector>

class ItemStore;
struct ClockLayout;
struct ClockText;
struct Palette;

// One line of the clock: a strftime format and its font.
struct ClockLine {
    QString format;
    paint::FontParts font;

    bool operator==(const ClockLine&) const = default;
};

// The lines the store holds, or the one line that an older or a new clock shows.
std::vector<ClockLine> readLines(const ItemStore& store);
// How long from `now` until a clock that shows seconds, or only minutes, next changes.
int msecsToNextTick(const QTime& now, bool seconds);

// Its lines, centred on the panel face.
class Clock : public ShelfWidget {
    Q_OBJECT

public:
    Clock(const Palette& palette, ItemStore* store, QWidget* parent);

    QString id() const override;
    int heightForWidth(int width) const override;
    int widthForHeight(int height) const override;
    // The lines and their fonts.
    QWidget* settingsPage() override;
    // Shows `time` until the next tick. Ticks follow the wall clock while the clock is visible.
    Q_INVOKABLE void setTime(const QDateTime& time);
    void setLines(const std::vector<ClockLine>& lines);

signals:
    void timeChanged(const QDateTime& time);

protected:
    void paintEvent(QPaintEvent* event) override;
    void showEvent(QShowEvent* event) override;
    void hideEvent(QHideEvent* event) override;

private:
    void tick();
    std::vector<ClockText> texts() const;
    // Of the widget's size, in the form its side asks for.
    ClockLayout layout() const;
    // The layout's size, whose length along the shelf is the clock's natural one.
    QSize layoutSize() const;

    const Palette& m_palette;
    ItemStore* m_store;
    std::vector<ClockLine> m_lines;
    QDateTime m_time;
    QTimer m_timer;
};
