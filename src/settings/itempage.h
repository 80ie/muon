#pragma once

#include <QWidget>

class ItemHeader;
class Panel;
class QLineEdit;
struct Config;
struct Palette;

// The page of an item: Photon's header, the plug-in's page where it has one, and Remove at the
// bottom. A change goes to the panel at once and into config.toml.
class ItemPage : public QWidget {
    Q_OBJECT

public:
    // `own` is the plug-in's page, or null; the page takes it as a child.
    ItemPage(Panel& panel, Config& config, QString configPath, QString key, QWidget* own,
        const Palette& palette, QWidget* parent);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    void rename(const QString& text);

    Panel& m_panel;
    Config& m_config;
    QString m_configPath;
    QString m_key;
    const Palette& m_palette;
    QLineEdit* m_name;
    QWidget* m_footer;
};
