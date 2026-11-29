#pragma once

#include "palette/palette.h"

#include <QWidget>

#include <vector>

class ColorsWell;
class ImageWell;
class PaletteEditor;
class QListWidget;
class QListWidgetItem;
class QPushButton;

// Palettes proposed from an image: the image and the colors it is made of, and the candidates
// built on them. Picking a candidate puts it in the editor.
class ImagePage : public QWidget {
    Q_OBJECT

public:
    ImagePage(PaletteEditor& editor, QWidget* parent);

    void open(const QString& path);

protected:
    void dragEnterEvent(QDragEnterEvent* event) override;
    void dropEvent(QDropEvent* event) override;

private:
    void choose();
    void pick(QListWidgetItem* item);
    void follow();

    PaletteEditor& m_editor;
    ImageWell* m_well;
    ColorsWell* m_colors;
    QPushButton* m_revert;
    QListWidget* m_candidates;
    std::vector<Palette> m_palettes;
};
