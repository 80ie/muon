#pragma once

#include <QColor>
#include <QImage>
#include <QLatin1StringView>
#include <QRect>
#include <QString>

#include <array>
#include <chrono>
#include <optional>

class QFont;
class QPainter;
class QPalette;
class QStyle;
struct Palette;

enum class Transport { Previous, Stop, PlayPause, Next };

// What separates the end of a scrolling line from its beginning coming round again.
inline constexpr QLatin1StringView marqueeGap("   ...   ");

// A line of text, centred while it fits; while `span` is not 0, drawn `scroll` pixels into a
// loop of itself and the gap.
struct Marquee {
    QString text;
    int scroll = 0;
    int span = 0;
};

void drawArt(
    QPainter& p, const QRect& well, const Palette& palette, Qt::Edge light, const QImage& art);
void drawLine(
    QPainter& p, const QRect& rect, const QColor& color, const QFont& font, const Marquee& line);
// The time played at the left, the track's length at the right.
void drawTimes(QPainter& p, const QRect& rect, const Palette& palette,
    std::chrono::microseconds played, std::chrono::microseconds length);
// The trackbar is a progress bar as `style` draws one, `fill` out of trackRange.
void drawTrack(
    QPainter& p, const QStyle& style, const QRect& track, const QPalette& palette, int fill);
// Where `style` puts a progress bar's chunks in `track`.
QRect trackContents(const QStyle& style, const QRect& track);
// The buttons' marks keep the reference's sizes whatever the buttons': a 7-pixel square, and
// triangles 5 wide by 7 tall. While `playing`, play is drawn as pause.
void drawTransport(QPainter& p, const std::array<QRect, 4>& buttons, const Palette& palette,
    Qt::Edge light, const std::array<bool, 4>& enabled, std::optional<Transport> down,
    bool playing);
