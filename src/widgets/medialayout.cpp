#include "widgets/medialayout.h"

#include <algorithm>
#include <cmath>

using namespace std::chrono;

namespace {

constexpr int inset = 6;
// One line of 10-point text.
constexpr int titleHeight = 16;
constexpr int buttonHeight = 22;
constexpr int buttonGap = 2;
constexpr int trackHeight = 10;
constexpr int gap = 6;
constexpr int titleGap = 4;
// Faster than this a moving fill only costs repaints.
constexpr milliseconds quickestStep(40);

} // namespace

MediaLayout mediaLayout(int width, QSize art, bool track)
{
    MediaLayout l;
    const int inner = width - 2 * inset;
    int y = 0;
    const auto row = [&](int height, int below = gap) {
        const QRect r(inset, y, inner, height);
        y += height + below;
        return r;
    };
    if (!art.isEmpty())
        l.art = row(std::min(inner, qRound(double(inner) * art.height() / art.width())));
    l.title = row(titleHeight, track ? titleGap : gap);
    if (track)
        l.track = row(trackHeight);
    const int buttonsTop = y;
    const int room = std::max(4, inner - 3 * buttonGap);
    int x = inset;
    for (int i = 0; i < 4; ++i) {
        const int buttonWidth = room / 4 + (i < room % 4);
        l.buttons[i] = QRect(x, buttonsTop, buttonWidth, buttonHeight);
        x += buttonWidth + buttonGap;
    }
    l.height = buttonsTop + buttonHeight;
    return l;
}

QRect trackInside(const QRect& track)
{
    return QRect(track.left() + 1, track.top() + 1, track.width() - 2, track.height() - 3);
}

int trackFill(const QRect& track, microseconds position, microseconds length)
{
    const double done = std::clamp(double(position.count()) / length.count(), 0.0, 1.0);
    return qRound(trackInside(track).width() * done);
}

microseconds trackPosition(const QRect& track, int x, microseconds length)
{
    const QRect inside = trackInside(track);
    const double done = std::clamp(double(x - inside.left()) / inside.width(), 0.0, 1.0);
    return microseconds(std::llround(length.count() * done));
}

milliseconds trackStep(const QRect& track, microseconds length, double rate)
{
    const double pixel = length.count() / (trackInside(track).width() * rate);
    return std::max(quickestStep, duration_cast<milliseconds>(duration<double, std::micro>(pixel)));
}

int marqueeStep(int offset, int span) { return span > 0 ? (offset + 1) % span : 0; }
