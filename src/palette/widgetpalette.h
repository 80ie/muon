#pragma once

#include "palette/palette.h"

#include <QPalette>

// The palette as Qt's widgets take it, for the windows muon shows.
QPalette widgetPalette(const Palette& palette);
