#pragma once

#include "panel/panel.h"
#include "sdk/section.h"

#include <QPointer>

class PaletteEditor;
class Placement;
class QCheckBox;
class QSpinBox;
class Shelves;
struct ShelfConfig;

// A shelf's page: Photon's picture of its side, whether it is open or comes out by itself, how it
// is resized, whether it has the corners it shares with other shelves, and the spacing between its
// widgets. A change goes to the panel at once and into config.toml.
class LayoutPage : public Sections {
    Q_OBJECT

public:
    LayoutPage(Shelves& shelves, Panel& panel, PaletteEditor& palette, QWidget* parent);

private:
    // Keeps the shelf's `option` as the user has `box`, and tells the panel through `set`.
    void keep(QCheckBox* box, bool ShelfConfig::* option, void (Panel::*set)(bool));
    void refresh();
    void setSide(Qt::Edge side);
    // The shelf's entry in the config, or null once its panel is gone.
    ShelfConfig* shelf() const;

    Shelves& m_shelves;
    // The page outlives a deleted panel until deleteLater takes it.
    QPointer<Panel> m_panel;
    PaletteEditor& m_palette;
    Placement* m_placement;
    QCheckBox* m_open;
    QCheckBox* m_autoShow;
    QCheckBox* m_increments;
    QCheckBox* m_corners;
    QSpinBox* m_spacing;
};
