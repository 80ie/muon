#pragma once

#include <QWidget>

class ItemHeader;
class Panel;
class QLineEdit;
class Section;
class Shelves;
struct Palette;

// The page of an item: Photon's header, the plug-in's page where it has one, and Remove at the
// bottom. A change goes to the panel at once and into config.toml.
class ItemPage : public QWidget {
    Q_OBJECT

public:
    // `own` is the plug-in's page, or null; the page takes it as a child.
    ItemPage(Shelves& shelves, Panel& panel, QString key, QWidget* own, const Palette& palette,
        QWidget* parent);

private:
    void rename(const QString& text);
    // Padding, Titlebar and Collapsed.
    Section* layoutSection(const Palette& palette);

    Shelves& m_shelves;
    Panel& m_panel;
    QString m_key;
    QLineEdit* m_name;
};
