#pragma once

#include <QWidget>

class Panel;
class QPushButton;
class QRadioButton;
class QSpinBox;
struct Config;

// Where the panel sits: its side, its width and the spacing between its widgets, with edit mode a
// button away. A change goes to the panel at once and into config.toml.
class LayoutPage : public QWidget {
    Q_OBJECT

public:
    LayoutPage(Panel& panel, Config& config, QString configPath, QWidget* parent);

signals:
    // The user chose the other side.
    void sideChanged();

private:
    void refresh();
    void setSide(Qt::Edge side);
    void save();

    Panel& m_panel;
    Config& m_config;
    QString m_configPath;
    QRadioButton* m_left;
    QRadioButton* m_right;
    QSpinBox* m_width;
    QSpinBox* m_spacing;
    QPushButton* m_edit;
};
