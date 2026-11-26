#pragma once

#include "paint/font.h"
#include "widgets/shelfwidget.h"

#include <QDateTime>
#include <QStringList>
#include <QTimer>

class ItemStore;
struct Palette;

// What the clock shows: its settings, all on or off.
struct ClockParts {
    bool date = true;
    bool seconds = false;
    bool ampm = true;

    bool operator==(const ClockParts&) const = default;
};

// The parts the store holds, the default for each it holds none of. Drops the keys an older clock
// wrote.
ClockParts readParts(ItemStore& store);
// Photon's `ddd-dd hh:mmAP` at `time` with only the parts that are on, then the same with the
// date off, then the seconds, then AM/PM, each that was on.
QStringList clockTexts(const QDateTime& time, ClockParts parts);
// How long from `now` until a clock that shows seconds, or only minutes, next changes.
int msecsToNextTick(const QTime& now, bool seconds);

// The first of its texts that fits, centred on the panel face.
class Clock : public ShelfWidget {
    Q_OBJECT

public:
    Clock(const Palette& palette, ItemStore* store, QWidget* parent);

    QString id() const override;
    int heightForWidth(int width) const override;
    // The parts and the font.
    QWidget* settingsPage() override;
    // Shows `time` until the next tick. Ticks follow the wall clock while the clock is visible.
    Q_INVOKABLE void setTime(const QDateTime& time);
    void setParts(const ClockParts& parts);
    void setTextFont(const paint::FontParts& parts);

protected:
    void paintEvent(QPaintEvent* event) override;
    void showEvent(QShowEvent* event) override;
    void hideEvent(QHideEvent* event) override;

private:
    void tick();
    paint::FontChoice drawnFont() const;
    void useFont();
    int lineHeight() const;

    const Palette& m_palette;
    ItemStore* m_store;
    ClockParts m_parts;
    paint::FontParts m_font;
    // The time as `clockTexts` gives it.
    QStringList m_texts;
    QTimer m_timer;
};
