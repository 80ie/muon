#pragma once

#include <QWidget>

#include <functional>

class PaletteEditor;
class QListWidget;
class QPushButton;

// Asks for a name, starting from `name`, and saves the edited palette under it, after confirming
// a replace. `saved` runs with the name once it is saved.
void askToSavePreset(PaletteEditor& editor, const QString& name, QWidget* parent,
    std::function<void(const QString&)> saved);

// The presets in palettes/, each drawn as its strip: load one into the editor, save the edited
// palette as one, delete one.
class PresetsPage : public QWidget {
    Q_OBJECT

public:
    PresetsPage(PaletteEditor& editor, QWidget* parent);

protected:
    void showEvent(QShowEvent* event) override;

private:
    void refresh();
    QString selected() const;
    void load();
    void remove();

    PaletteEditor& m_editor;
    QListWidget* m_list;
    QPushButton* m_load;
    QPushButton* m_delete;
};
