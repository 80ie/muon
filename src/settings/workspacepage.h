#pragma once

class Panel;
class QString;
class QWidget;
struct Config;
struct Palette;

// The workspace's page: its font, which every item's font takes the parts it leaves unset from. A
// change goes to the panel at once and into config.toml.
QWidget* workspacePage(Panel& panel, Config& config, const QString& configPath,
    const Palette& palette, QWidget* parent);
