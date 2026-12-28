#pragma once

// The tray's grid: a square for each icon, and the face left of the first and right of the last.
constexpr int traySlot = 26;
constexpr int trayInset = 6;
constexpr int trayIcon = 22;

// How many icons fit across a tray widget `width` wide, less its inset on each side.
int trayColumns(int width);
// The height of a tray widget `width` wide holding `icons`, at least one row.
int trayHeight(int width, int icons);
