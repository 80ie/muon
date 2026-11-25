#pragma once

#include "widgets/shelfwidget.h"

#include <QDateTime>
#include <QStringList>
#include <QTimer>

struct Palette;

// The formats one to a line, a newline in a format written as a backslash and an n, and back.
// Empty lines are no format.
QString formatLines(const QStringList& formats);
QStringList formatsFromLines(const QString& lines);
// Whether a QDateTime format shows seconds, which decides how often the clock changes.
bool showsSeconds(QStringView format);
// How long from `now` until a clock that shows seconds, or only minutes, next changes.
int msecsToNextTick(const QTime& now, bool seconds);
// The format tokens, each beside what it gives at `now`, in columns for a fixed-pitch font.
QString syntaxSheet(const QDateTime& now);

// The time as the first of its formats that fits, centred on the panel face.
class Clock : public ShelfWidget {
    Q_OBJECT

public:
    Clock(const Palette& palette, const QStringList& formats, QWidget* parent);

    QString id() const override;
    int heightForWidth(int width) const override;
    // The formats, one to a line.
    QWidget* settingsPage() override;
    // Shows `time` until the next tick. Ticks follow the wall clock while the clock is visible.
    void setTime(const QDateTime& time);
    void setFormats(const QStringList& formats);

signals:
    // setFormats() changed them.
    void formatsChosen(const QStringList& formats);

protected:
    void paintEvent(QPaintEvent* event) override;
    void showEvent(QShowEvent* event) override;
    void hideEvent(QHideEvent* event) override;

private:
    void tick();

    const Palette& m_palette;
    QStringList m_formats;
    bool m_seconds = false;
    // The time in each of the formats.
    QStringList m_texts;
    QTimer m_timer;
};
