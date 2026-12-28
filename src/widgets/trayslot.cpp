#include "widgets/trayslot.h"

#include <algorithm>

int trayColumns(int width) { return std::max(1, (width - 2 * trayInset) / traySlot); }

int trayHeight(int width, int icons)
{
    const int columns = trayColumns(width);
    return std::max(1, (icons + columns - 1) / columns) * traySlot;
}
