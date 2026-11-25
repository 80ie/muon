#pragma once

#include "paint/font.h"
#include "widgets/shelfwidget.h"

#include <QDateTime>
#include <QList>
#include <QStringList>
#include <QTimer>

#include <utility>

class ItemStore;
struct Palette;

// The formats the store holds, the default where it holds none. Drops the keys an older clock
// wrote.
QStringList readFormats(ItemStore& store);
// The formats one to a line, a newline in a format written as a backslash and an n, and back.
// Empty lines are no format.
QString formatLines(const QStringList& formats);
QStringList formatsFromLines(const QString& lines);
// Whether a QDateTime format shows seconds, which decides how often the clock changes.
bool showsSeconds(QStringView format);
// How long from `now` until a clock that shows seconds, or only minutes, next changes.
int msecsToNextTick(const QTime& now, bool seconds);
// The format tokens, each with what it gives at `now`.
QList<std::pair<QString, QString>> syntaxTokens(const QDateTime& now);
// The tokens beside what they give, in columns for a fixed-pitch font.
QString syntaxSheet(const QDateTime& now);

// The time as the first of its formats that fits, centred on the panel face.
class Clock : public ShelfWidget {
    Q_OBJECT

public:
    Clock(const Palette& palette, ItemStore* store, QWidget* parent);

    QString id() const override;
    int heightForWidth(int width) const override;
    // The formats, one to a line.
    QWidget* settingsPage() override;
    // Shows `time` until the next tick. Ticks follow the wall clock while the clock is visible.
    Q_INVOKABLE void setTime(const QDateTime& time);
    void setFormats(const QStringList& formats);
    void setTextFont(const paint::FontChoice& choice);

protected:
    void paintEvent(QPaintEvent* event) override;
    void showEvent(QShowEvent* event) override;
    void hideEvent(QHideEvent* event) override;

private:
    void tick();
    int lineHeight() const;

    const Palette& m_palette;
    ItemStore* m_store;
    QStringList m_formats;
    paint::FontChoice m_font;
    bool m_seconds = false;
    // The time in each of the formats.
    QStringList m_texts;
    QTimer m_timer;
};
