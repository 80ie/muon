#pragma once

#include <QWidget>

class Panel;
class QCheckBox;
class QLineEdit;
struct Config;

// The page of an item: its name, type, icon and description, and whether it is in a window of its
// own, with the plug-in's page under them where it has one, and Remove at the bottom. A change goes
// to the panel at once and into config.toml.
class ItemPage : public QWidget {
    Q_OBJECT

public:
    // `own` is the plug-in's page, or null; the page takes it as a child.
    ItemPage(Panel& panel, Config& config, QString configPath, QString key, QWidget* own,
        QWidget* parent);

private:
    void rename(const QString& text);
    void refresh();

    Panel& m_panel;
    Config& m_config;
    QString m_configPath;
    QString m_key;
    QLineEdit* m_name;
    QCheckBox* m_window;
};
