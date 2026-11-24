#include "widgets/mediapaint.h"
#include "paint/bevel.h"
#include "palette/palette.h"
#include "widgets/medialayout.h"

#include <QPainter>
#include <QPolygon>
#include <QStyleOptionProgressBar>

namespace {

constexpr int artInset = 4;
// A mark is 7 pixels tall, 3 either side of its centre row, in a 22-pixel button.
constexpr double markScale = 3 / 22.0;

int baseline(const QRect& r, const QFontMetrics& metrics)
{
    return r.top() + (r.height() + metrics.capHeight()) / 2;
}

void triangle(QPainter& p, int x, int y, int half, int w, bool left)
{
    if (left)
        p.drawPolygon(
            QPolygon({ QPoint(x + w, y - half), QPoint(x + w, y + half + 1), QPoint(x, y) }));
    else
        p.drawPolygon(QPolygon({ QPoint(x, y - half), QPoint(x, y + half + 1), QPoint(x + w, y) }));
}

void glyph(QPainter& p, QPoint centre, int half, Transport which, bool playing)
{
    const int x = centre.x();
    const int y = centre.y();
    const int size = 2 * half + 1;
    const int w = qRound(size * 5 / 7.0);
    switch (which) {
    case Transport::Previous:
        triangle(p, x - (w + 1), y, half, w, true);
        triangle(p, x - 1, y, half, w, true);
        break;
    case Transport::Stop:
        p.drawRect(x - half, y - half, size, size);
        break;
    case Transport::PlayPause:
        if (playing) {
            const int b = qRound(size * 2 / 7.0);
            p.drawRect(x - half, y - half, b, size);
            p.drawRect(x - half + 2 * b, y - half, b, size);
        } else {
            triangle(p, x - w / 2, y, half, w, false);
        }
        break;
    case Transport::Next:
        triangle(p, x - (w - 1), y, half, w, false);
        triangle(p, x + 1, y, half, w, false);
        break;
    }
}

QFont styled(QFont font, const Run& run)
{
    font.setBold(run.bold);
    font.setItalic(run.italic);
    return font;
}

// Gives where the runs end.
int drawRuns(QPainter& p, int x, int y, const QFont& font, const std::vector<Run>& runs)
{
    for (const Run& run : runs) {
        p.setFont(styled(font, run));
        p.drawText(x, y, run.text);
        x += p.fontMetrics().horizontalAdvance(run.text);
    }
    p.setFont(font);
    return x;
}

QStyleOptionProgressBar trackOption(const QRect& track)
{
    QStyleOptionProgressBar option;
    option.rect = track;
    option.state = QStyle::State_Enabled | QStyle::State_Horizontal;
    option.textVisible = false;
    return option;
}

} // namespace

void drawArt(
    QPainter& p, const QRect& well, const Palette& palette, Qt::Edge light, const QImage& art)
{
    paint::trough(p, well, palette, light);
    const QRect box = well.adjusted(artInset, artInset, -artInset, -artInset);
    const QImage scaled = art.scaled(box.size(), Qt::KeepAspectRatio, Qt::SmoothTransformation);
    p.drawImage(box.left() + (box.width() - scaled.width()) / 2,
        box.top() + (box.height() - scaled.height()) / 2, scaled);
}

int lineWidth(const std::vector<Run>& runs, const QFont& font, const QPaintDevice* device)
{
    int width = 0;
    for (const Run& run : runs)
        width += QFontMetrics(styled(font, run), device).horizontalAdvance(run.text);
    return width;
}

void drawLine(
    QPainter& p, const QRect& rect, const QColor& color, const QFont& font, const Marquee& line)
{
    p.save();
    p.setFont(font);
    const int y = baseline(rect, p.fontMetrics());
    p.setClipRect(rect);
    p.setPen(color);
    if (line.span > 0) {
        const int x = rect.left() - line.scroll;
        for (const int start : { x, x + line.span })
            p.drawText(drawRuns(p, start, y, font, line.runs), y, marqueeGap);
    } else {
        const int width = lineWidth(line.runs, font, p.device());
        drawRuns(p, rect.left() + (rect.width() - width) / 2, y, font, line.runs);
    }
    p.restore();
}

void drawTimes(QPainter& p, const QRect& rect, const Palette& palette,
    std::chrono::microseconds played, std::chrono::microseconds length)
{
    const int y = baseline(rect, p.fontMetrics());
    const QString total = trackTime(length);
    p.setPen(palette.ink);
    p.drawText(rect.left(), y, trackTime(played));
    p.drawText(rect.right() + 1 - p.fontMetrics().horizontalAdvance(total), y, total);
}

void drawTrack(
    QPainter& p, const QStyle& style, const QRect& track, const Palette& palette, int fill)
{
    QStyleOptionProgressBar option = trackOption(track);
    // The roles the Windows style reads for a progress bar.
    option.palette.setColor(QPalette::Window, palette.tone(0));
    option.palette.setColor(QPalette::Light, palette.tone(4));
    option.palette.setColor(QPalette::Midlight, palette.tone(3));
    option.palette.setColor(QPalette::Dark, palette.tone(-4));
    option.palette.setColor(QPalette::Shadow, palette.ink);
    option.palette.setColor(QPalette::Highlight, palette.fill);
    option.maximum = trackRange;
    option.progress = fill;
    style.drawControl(QStyle::CE_ProgressBar, &option, &p);
}

QRect trackContents(const QStyle& style, const QRect& track)
{
    const QStyleOptionProgressBar option = trackOption(track);
    return style.subElementRect(QStyle::SE_ProgressBarContents, &option);
}

void drawTransport(QPainter& p, const std::array<QRect, 4>& buttons, const Palette& palette,
    Qt::Edge light, const std::array<bool, 4>& enabled, std::optional<Transport> down, bool playing)
{
    for (int i = 0; i < 4; ++i) {
        const auto which = Transport(i);
        const bool pressed = down == which;
        paint::button(p, buttons[i], palette, pressed, light);
        p.save();
        p.setRenderHint(QPainter::Antialiasing, false);
        p.setPen(Qt::NoPen);
        p.setBrush(enabled[i] ? palette.ink : palette.tone(-4));
        // Photon's whole press animation: the mark moves a pixel down and away from the light.
        const QPoint shift(light == Qt::LeftEdge ? 1 : -1, 1);
        const int half = qRound(buttons[i].height() * markScale);
        glyph(p, buttons[i].center() + (pressed ? shift : QPoint()), half, which, playing);
        p.restore();
    }
}
