#pragma once

#include "palette/palette.h"
#include "sdk/section.h"

#include <vector>

class ImageWell;
class PaletteEditor;
class QLabel;
class QListWidget;

// Palettes proposed from an image: the image and the colors it is made of, and the candidates
// built on them. Picking a candidate puts it in the editor.
class ImagePage : public Sections {
    Q_OBJECT

public:
    ImagePage(PaletteEditor& editor, QWidget* parent);

    void open(const QString& path);

protected:
    void dragEnterEvent(QDragEnterEvent* event) override;
    void dropEvent(QDropEvent* event) override;

private:
    void choose();

    PaletteEditor& m_editor;
    ImageWell* m_well;
    QLabel* m_colors;
    QListWidget* m_candidates;
    std::vector<Palette> m_palettes;
};
