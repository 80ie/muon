#include "widgets/taskpaint.h"
#include "paint/bevel.h"
#include "paint/font.h"
#include "palette/palette.h"
#include "widgets/tasklayout.h"

#include <QPainter>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace {

// The button height that the icon slot below is placed for; a taller button centres it.
constexpr int photonButtonHeight = 22;
// A row's icon slot from the button's top left, and where its title begins.
constexpr QRect iconSlot(5, 1, 24, 18);
constexpr int titleLeft = 33;
// The title's distance from the button's right edge: both rings and 4 px clear.
constexpr int titleRight = 6;

struct Parts {
    QRect icon;
    // Empty where the button shows no title.
    QRect title;
};

bool showsTitle(const QRect& tile) { return tile.width() >= 2 * tile.height(); }

// A button with less than `leastTitle` for its title shows its icon alone, centred.
Parts rowParts(const QRect& button, int buttonHeight, int leastTitle)
{
    const int left = button.left() + titleLeft;
    const int lower = (buttonHeight - photonButtonHeight) / 2;
    const QRect icon = iconSlot.translated(button.left(), button.top() + lower);
    const QRect title(left, button.top(), button.right() + 1 - titleRight - left, buttonHeight);
    if (title.width() >= leastTitle)
        return { icon, title };
    const int width = std::min(iconSlot.width(), button.width());
    return { QRect(button.left() + (button.width() - width) / 2, icon.top(), width, icon.height()),
        QRect() };
}

// The icon is three quarters of the tile's height, as Photon's 24 in 32, and centred when the
// tile shows no title.
Parts tileParts(const QRect& button)
{
    const int size = button.height() * 3 / 4;
    const int inset = (button.height() - size) / 2;
    const bool titled = showsTitle(button);
    const QRect icon(button.left() + (titled ? inset : (button.width() - size) / 2),
        button.top() + inset, size, size);
    if (!titled)
        return { icon, QRect() };
    const int left = icon.right() + 1 + inset;
    return { icon,
        QRect(left, button.top(), button.right() + 1 - titleRight - left, button.height()) };
}

Parts partsOf(const QRect& button, bool tile, int buttonHeight, const QFontMetrics& metrics)
{
    return tile ? tileParts(button)
                : rowParts(button, buttonHeight, metrics.horizontalAdvance(u"..."_s));
}

void drawButton(QPainter& p, const QRect& r, const Client& client, const Palette& palette)
{
    paint::taskButton(p, r, palette, client.focused);
    if (client.minimized)
        paint::minimizedMark(p, r, palette);
}

// The icon that fits `box` in the screen's pixels is drawn as it is, centred; one that does not
// is scaled down. A theme icon is rendered to fit.
void drawIcon(QPainter& p, const Client& client, const QRect& box, bool themeIcons)
{
    const qreal ratio = p.device()->devicePixelRatioF();
    const QSize room(qRound(box.width() * ratio), qRound(box.height() * ratio));
    QImage icon = iconImage(client, room, themeIcons);
    icon.setDevicePixelRatio(ratio);
    const QPointF spare((room.width() - icon.width()) / 2, (room.height() - icon.height()) / 2);
    p.drawImage(QPointF(box.topLeft()) + spare / ratio, icon);
}

// Cut to the box's width and centred in its height.
void drawTitle(QPainter& p, const QRect& box, const Client& client, const Palette& palette)
{
    const QFontMetrics metrics = p.fontMetrics();
    p.setPen(palette.ink);
    p.drawText(box.left(), box.top() + (box.height() + metrics.capHeight()) / 2,
        paint::elided(titleOf(client), metrics, box.width()));
}

// Scaled to cover `box`'s width and `height` pixels, top first, so that a box shorter than
// `height` crops the capture rather than squashing it. Scaled in the screen's pixels.
void drawCropped(QPainter& p, const QImage& image, const QRect& box, int height)
{
    const qreal ratio = p.device()->devicePixelRatio();
    const double scale
        = ratio * std::max(double(box.width()) / image.width(), double(height) / image.height());
    QImage scaled = image.scaled(qRound(image.width() * scale), qRound(image.height() * scale),
        Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    scaled.setDevicePixelRatio(ratio);
    const int width = qRound(scaled.deviceIndependentSize().width());
    p.save();
    p.setClipRect(box, Qt::IntersectClip);
    p.drawImage(box.left() + (box.width() - width) / 2, box.top(), scaled);
    p.restore();
}

// In its button below the title, `height` tall, in an outline.
void drawThumbnail(QPainter& p, const QRect& button, const Client& client, int height, int full,
    const Palette& palette)
{
    const QRect box(button.left() + thumbnailSide,
        button.bottom() + 1 - thumbnailBelow - height - 2, button.width() - 2 * thumbnailSide,
        height + 2);
    p.setPen(palette.outline);
    p.drawRect(box.adjusted(0, 0, -1, -1));
    drawCropped(p, client.thumbnail, box.adjusted(1, 1, -1, -1), full);
}

} // namespace

QString titleOf(const Client& client)
{
    return client.title.isEmpty() ? u"(untitled)"_s : client.title;
}

void drawTask(QPainter& p, const QRect& button, const Client& client, int thumbnail,
    const TaskLook& look, const Palette& palette)
{
    const Parts parts = partsOf(button, client.pinned, look.buttonHeight, p.fontMetrics());
    drawButton(p, button, client, palette);

    const QRect icon = parts.icon.translated(client.focused ? 1 : 0, 0);
    if (!client.icons.empty() || !client.themeIcon.isEmpty()) {
        drawIcon(p, client, icon, look.themeIcons);
    } else if (client.pinned) {
        p.setPen(palette.ink);
        p.drawText(icon, Qt::AlignCenter, client.title.isEmpty() ? u"?"_s : client.title.left(1));
    }
    if (!parts.title.isEmpty())
        drawTitle(p, parts.title, client, palette);
    if (thumbnail > 0)
        drawThumbnail(p, button, client, thumbnail, look.thumbnailHeight, palette);
}

bool isTitleCut(
    const QRect& button, const Client& client, int buttonHeight, const QFontMetrics& metrics)
{
    const QRect title = partsOf(button, client.pinned, buttonHeight, metrics).title;
    return title.isEmpty() || metrics.horizontalAdvance(titleOf(client)) > title.width();
}
