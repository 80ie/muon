#pragma once

#include "widgets/mediaformat.h"
#include "widgets/medialayout.h"

#include <QColor>
#include <QImage>
#include <QRect>

#include <array>
#include <chrono>
#include <optional>
#include <vector>

class QFont;
class QPainter;
class QStyle;
struct Palette;

enum class Transport { Previous, Stop, PlayPause, Next };

// What a display says, and for one that scrolls, how many characters it has scrolled by. The text
// is empty for a display that says nothing, or is not shown.
struct Marquee {
    std::vector<Run> text;
    bool shown = false;
    bool scrolls = false;
    int step = 0;
};

void drawArt(QPainter& p, const QRect& well, const Palette& palette, const QImage& art);
// Whether `runs` in `font` fit a display field `width` wide, so that it need not scroll them.
bool fitsDisplay(int width, const QFont& font, const std::vector<Run>& runs);
// A display field, with `line`'s text from its `step`th character in `font`. Scrolling stays left.
void drawDisplay(QPainter& p, const QRect& rect, const Palette& palette, const Marquee& line,
    const QFont& font, MediaAlignment alignment);
// The time played at the left, the track's length at the right.
void drawTimes(QPainter& p, const QRect& rect, const Palette& palette,
    std::chrono::microseconds played, std::chrono::microseconds length);
// The trackbar is a progress bar as `style` draws one, `fill` out of trackRange.
void drawTrack(
    QPainter& p, const QStyle& style, const QRect& track, const Palette& palette, int fill);
// Where `style` puts a progress bar's chunks in `track`.
QRect trackContents(const QStyle& style, const QRect& track);
// While `playing`, play is drawn as pause.
void drawTransport(QPainter& p, const std::array<QRect, 4>& buttons, const Palette& palette,
    const std::array<bool, 4>& enabled, std::optional<Transport> down, bool playing);
