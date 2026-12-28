#pragma once

#include "windows/client.h"

#include <QRect>
#include <QString>

class QFontMetrics;
class QPainter;
struct Palette;

struct TaskLook {
    // The button height the icon is centred in; a tile is as tall as its rect.
    int buttonHeight;
    bool themeIcons;
    // The height a capture is scaled to cover, which a shorter thumbnail crops.
    int thumbnailHeight;
};

QString titleOf(const Client& client);

// The task's button in `button`, a tile if the client is pinned, its title in the painter's font.
// A `thumbnail` above 0 is the height of the capture under the title.
void drawTask(QPainter& p, const QRect& button, const Client& client, int thumbnail,
    const TaskLook& look, const Palette& palette);

// Whether the title is not all there to be read: cut, or not shown.
bool isTitleCut(
    const QRect& button, const Client& client, int buttonHeight, const QFontMetrics& metrics);
