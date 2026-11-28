#include "widgets/medialayout.h"

#include <algorithm>
#include <cmath>

using namespace Qt::StringLiterals;
using namespace std::chrono;

namespace {

// Photon's CD Player, in its item's box: the field 2 px in and 1 below the top, 1 px above the
// buttons, which are 2 px from the bottom.
constexpr int margin = 2;
constexpr int top = 1;
constexpr int gap = 1;
constexpr int bottom = 2;
constexpr int trackInset = 6;
constexpr int trackHeight = 16;
constexpr int timesHeight = 16;
constexpr int timesGap = 2;
constexpr int trackGap = 6;

} // namespace

int displayWidth(int width) { return width - 2 * margin; }

int displayTextX(const QRect& field, int advance, MediaAlignment alignment)
{
    const int left = field.left() + displayTextInset;
    const int room = field.width() - displayTextInset - displayFillRight;
    switch (alignment) {
    case MediaAlignment::Left:
        return left;
    case MediaAlignment::Center:
        return left + (room - advance) / 2;
    case MediaAlignment::Right:
        return left + room - advance;
    }
    return left;
}

MediaLayout mediaLayout(int width, std::array<bool, 2> fields, QSize art, bool track,
    int widthShare, int heightShare, int fieldHeight)
{
    MediaLayout l;
    int y = top;
    const int inner = displayWidth(width);
    const auto row = [&](int inset, int height, int below) {
        const QRect r(inset, y, width - 2 * inset, height);
        y += height + below;
        return r;
    };
    const auto [title, subtitle] = fields;
    if (title)
        l.title = row(margin, fieldHeight, gap);
    if (subtitle)
        l.subtitle = row(margin, fieldHeight, gap);
    if (!art.isEmpty())
        l.art
            = row(margin, std::min(inner, qRound(double(inner) * art.height() / art.width())), gap);
    const int buttonWidth = qRound(widthShare / 100.0 * inner / 4);
    const int buttonHeight = qRound(heightShare / 100.0 * buttonWidth);
    const int left = (width - 4 * buttonWidth + 1) / 2;
    for (int i = 0; i < 4; ++i)
        l.buttons[i] = QRect(left + i * buttonWidth, y, buttonWidth, buttonHeight);
    y += buttonHeight + (track ? trackGap : bottom);
    if (track) {
        l.track = row(trackInset, trackHeight, timesGap);
        l.times = row(trackInset, timesHeight, bottom);
    }
    l.height = y;
    return l;
}

int trackFill(microseconds position, microseconds length)
{
    const double done = std::clamp(double(position.count()) / length.count(), 0.0, 1.0);
    return qRound(trackRange * done);
}

microseconds trackPosition(const QRect& contents, int x, microseconds length)
{
    const double done = std::clamp(double(x - contents.left()) / contents.width(), 0.0, 1.0);
    return microseconds(std::llround(length.count() * done));
}

QString trackTime(microseconds time)
{
    const qint64 s = duration_cast<seconds>(time).count();
    if (s < 3600)
        return u"%1:%2"_s.arg(s / 60).arg(s % 60, 2, 10, u'0');
    return u"%1:%2:%3"_s.arg(s / 3600).arg(s / 60 % 60, 2, 10, u'0').arg(s % 60, 2, 10, u'0');
}

milliseconds untilNextSecond(microseconds position, double rate)
{
    const microseconds left = floor<seconds>(position) + 1s - position;
    return ceil<milliseconds>(duration<double, std::micro>(left.count() / rate));
}

int marqueeStep(int offset, int span) { return span > 0 ? (offset + 1) % span : 0; }
