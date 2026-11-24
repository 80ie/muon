#include "widgets/medialayout.h"
#include "paint/font.h"

#include <algorithm>
#include <cmath>

using namespace Qt::StringLiterals;
using namespace std::chrono;

namespace {

constexpr int inset = 6;
// One line of 10-point text.
constexpr int lineHeight = 16;
constexpr int buttonGap = 2;
constexpr int trackHeight = 16;
constexpr int timesGap = 2;
constexpr int gap = 6;

} // namespace

int lineHeightAt(int points) { return qRound(double(lineHeight) * points / paint::textPoints); }

MediaLayout mediaLayout(
    int width, std::array<int, 2> lines, QSize art, bool track, int buttonHeight)
{
    MediaLayout l;
    const int inner = width - 2 * inset;
    int y = 0;
    const auto row = [&](int height, int below) {
        const QRect r(inset, y, inner, height);
        y += height + below;
        return r;
    };
    const auto [title, subtitle] = lines;
    if (title > 0)
        l.title = row(title, subtitle > 0 ? 0 : gap);
    if (subtitle > 0)
        l.subtitle = row(subtitle, gap);
    if (!art.isEmpty())
        l.art = row(std::min(inner, qRound(double(inner) * art.height() / art.width())), gap);
    const QRect strip = row(buttonHeight, track ? gap : 0);
    const int room = std::max(4, inner - 3 * buttonGap);
    int x = inset;
    for (int i = 0; i < 4; ++i) {
        const int buttonWidth = room / 4 + (i < room % 4);
        l.buttons[i] = QRect(x, strip.top(), buttonWidth, buttonHeight);
        x += buttonWidth + buttonGap;
    }
    if (track) {
        l.track = row(trackHeight, timesGap);
        l.times = row(lineHeight, 0);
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
