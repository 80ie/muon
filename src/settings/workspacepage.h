#pragma once

class QWidget;
class Shelves;
struct Palette;

// The workspace's page: its font, which every item's font takes the parts it leaves unset from. A
// change goes to the panels at once and into config.toml.
QWidget* workspacePage(Shelves& shelves, const Palette& palette, QWidget* parent);
