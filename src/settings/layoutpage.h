#pragma once

#include "sdk/section.h"

class Panel;
class PaletteEditor;
class Placement;
class QSpinBox;
struct Config;

// The shelf's page: Photon's picture of its side, and the spacing between its widgets. A change
// goes to the panel at once and into config.toml.
class LayoutPage : public Sections {
    Q_OBJECT

public:
    LayoutPage(Panel& panel, Config& config, QString configPath, PaletteEditor& palette,
        QWidget* parent);

private:
    void refresh();
    void setSide(Qt::Edge side);
    void save();

    Panel& m_panel;
    Config& m_config;
    QString m_configPath;
    PaletteEditor& m_palette;
    Placement* m_placement;
    QSpinBox* m_spacing;
};
