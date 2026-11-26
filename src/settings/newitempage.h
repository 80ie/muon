#pragma once

#include "sdk/section.h"

class Panel;
class QTreeWidget;
struct Config;
struct Palette;

// The page of a New Item: `New Type:` and a list of the types that fit the shelf, each by icon and
// name, in Photon's box.
class NewItemPage : public Body {
    Q_OBJECT

public:
    NewItemPage(const Panel& panel, const Config& config, const Palette& palette, QWidget* parent);

signals:
    // The user clicked the type `type`.
    void chosen(const QString& type);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    const Palette& m_palette;
    QTreeWidget* m_types;
};
