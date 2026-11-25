#pragma once

#include <QImage>

class Catalog;
struct Config;
struct Palette;

// The panel as `config` lays it out, drawn offscreen with canned data in place of anything
// live, the time and the font among it. The items are `catalog`'s.
QImage renderPanel(const Palette& palette, const Config& config, const Catalog& catalog);
