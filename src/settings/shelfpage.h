#pragma once

#include <QString>
#include <QWidget>

class PaletteEditor;
class Panel;
class Shelves;
struct ShelfConfig;

// The page of a shelf: Photon's header with its name, its layout, and Remove at the bottom.
class ShelfPage : public QWidget {
public:
    ShelfPage(Shelves& shelves, Panel& panel, PaletteEditor& palette, QWidget* parent);

    // What the tree and the page call `shelf`.
    static QString title(const ShelfConfig& shelf);
};
