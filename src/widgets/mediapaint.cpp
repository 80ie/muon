#include "widgets/mediapaint.h"
#include "paint/bevel.h"
#include "palette/palette.h"
#include "widgets/medialayout.h"

#include <QPainter>
#include <QStyleOptionProgressBar>

#include <span>
#include <string_view>

namespace {

constexpr int artInset = 4;
// Where a display's text starts, from the field's left: its first glyph's ink is 3 px in.
constexpr int textInset = 2;
// How far the fill, which has the etch and the outline on its right, ends from the field's edge.
constexpr int fillRight = 2;

// Photon's transport glyphs, as cdplayer.so holds them. A # is ink.
constexpr std::string_view rewindBits[] { "...#...#", "..##..##", ".###.###", "########",
    ".###.###", "..##..##", "...#...#" };
constexpr std::string_view stopBits[] { "######", "######", "######", "######", "######",
    "######" };
constexpr std::string_view playBits[] { "#...", "##..", "###.", "####", "###.", "##..", "#..." };
constexpr std::string_view pauseBits[] { "##.##", "##.##", "##.##", "##.##", "##.##", "##.##",
    "....." };
constexpr std::string_view forwardBits[] { "#...#...", "##..##..", "###.###.", "########",
    "###.###.", "##..##..", "#...#..." };

std::span<const std::string_view> bitmap(Transport which, bool playing)
{
    switch (which) {
    case Transport::Previous:
        return rewindBits;
    case Transport::Stop:
        return stopBits;
    case Transport::PlayPause:
        return playing ? std::span<const std::string_view>(pauseBits) : playBits;
    case Transport::Next:
        return forwardBits;
    }
    return { };
}

int baseline(const QRect& r, const QFontMetrics& metrics)
{
    return r.top() + (r.height() + metrics.capHeight()) / 2;
}

QFont styled(QFont font, const Run& run)
{
    if (run.bold)
        font.setBold(true);
    if (run.italic)
        font.setItalic(true);
    return font;
}

void drawRuns(QPainter& p, int x, int y, const QFont& font, const std::vector<Run>& runs)
{
    for (const Run& run : runs) {
        p.setFont(styled(font, run));
        p.drawText(x, y, run.text);
        x += p.fontMetrics().horizontalAdvance(run.text);
    }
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

void drawArt(QPainter& p, const QRect& well, const Palette& palette, const QImage& art)
{
    paint::trough(p, well, palette);
    const QRect box = well.adjusted(artInset, artInset, -artInset, -artInset);
    const QImage scaled = art.scaled(box.size(), Qt::KeepAspectRatio, Qt::SmoothTransformation);
    p.drawImage(box.left() + (box.width() - scaled.width()) / 2,
        box.top() + (box.height() - scaled.height()) / 2, scaled);
}

bool fitsDisplay(int width, const QFont& font, const std::vector<Run>& runs)
{
    int advance = 0;
    for (const Run& run : runs)
        advance += QFontMetrics(styled(font, run)).horizontalAdvance(run.text);
    return advance <= width - textInset - fillRight;
}

void drawDisplay(
    QPainter& p, const QRect& rect, const Palette& palette, const Marquee& line, const QFont& font)
{
    paint::textField(p, rect, palette);
    p.save();
    p.setFont(font);
    p.setPen(palette.ink);
    // The fill, which has the etch, the outline and the bevel on its left and top.
    p.setClipRect(rect.adjusted(3, 3, -fillRight, -2));
    drawRuns(p, rect.left() + textInset, baseline(rect, p.fontMetrics()), font,
        rotated(line.text, line.step));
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
    const std::array<bool, 4>& enabled, std::optional<Transport> down, bool playing)
{
    for (int i = 0; i < 4; ++i) {
        const bool pressed = down == Transport(i);
        paint::etchedButton(p, buttons[i], palette, pressed);
        const auto rows = bitmap(Transport(i), playing);
        const QRect face = buttons[i].adjusted(3, 3, -3, -3);
        // Photon's whole press animation: the glyph moves a pixel down and right.
        const QPoint at = face.topLeft()
            + QPoint((face.width() - int(rows.front().size())) / 2,
                (face.height() - int(rows.size())) / 2)
            + (pressed ? QPoint(1, 1) : QPoint());
        const QColor color = enabled[i] ? palette.ink : palette.tone(-4);
        for (int y = 0; y < int(rows.size()); ++y)
            for (int x = 0; x < int(rows[y].size()); ++x)
                if (rows[y][x] == '#')
                    p.fillRect(at.x() + x, at.y() + y, 1, 1, color);
    }
}
