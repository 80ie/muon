#pragma once

#include "sdk/section.h"

class Panel;
class QTreeWidget;
class Shelves;
struct Palette;

// The page of a New Item: `New Type:` with Browse… under it, and a list of the types that fit the
// shelf, each by icon and name, in Photon's box.
class NewItemPage : public Body {
    Q_OBJECT

public:
    NewItemPage(
        const Shelves& shelves, const Panel& panel, const Palette& palette, QWidget* parent);

signals:
    // The user clicked the type `type`.
    void chosen(const QString& type);
    // The user chose the plug-in `file` to browse for a type.
    void browsed(const QString& file);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    const Palette& m_palette;
    QTreeWidget* m_types;
};
